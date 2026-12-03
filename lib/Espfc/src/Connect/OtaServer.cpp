#include "Connect/OtaServer.hpp"

#ifdef ESPFC_OTA

#include <Arduino.h>

#ifdef ESP32
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <esp_ota_ops.h>
#endif

namespace Espfc::Connect {

namespace {

WebServer* server = nullptr;
bool active = false;
bool done = false;
bool failed = false;
bool headerChecked = false;
const char* failReason = nullptr;
uint32_t rebootAt = 0;
size_t gotBytes = 0;
size_t slotSize = 0;

#define ESPFC_VERSION_STR_HELPER(x) #x
#define ESPFC_VERSION_STR(x) ESPFC_VERSION_STR_HELPER(x)

// ESP app binaries start with 0xE9 and carry esp_app_desc_t at offset 0x20,
// whose first word is 0xABCD5432. A merged image starts with the bootloader
// and fails the second test, which is how a wrong file gets rejected instead
// of bricking the app slot.
constexpr uint32_t APP_DESC_MAGIC = 0xABCD5432u;
constexpr size_t APP_DESC_OFFSET = 0x20;

const char PAGE_HEAD[] PROGMEM = R"HTML(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>esp-fc ota</title>
<style>
body{font:14px/1.5 monospace;margin:24px auto;max-width:640px;padding:0 16px;color:#111;background:#fff}
h1{font-size:15px;font-weight:700;margin:0 0 16px}
table{border-collapse:collapse;margin:0 0 20px}
td{padding:2px 18px 2px 0;vertical-align:top}
td.k{color:#555}
hr{border:0;border-top:1px solid #ddd;margin:20px 0}
input[type=file]{display:block;margin:0 0 12px}
button{font:inherit;padding:6px 14px}
pre{white-space:pre-wrap;margin:12px 0 0;color:#333;min-height:3em}
</style></head><body>
<h1>esp-fc / browser firmware update</h1>
<table>)HTML";

const char PAGE_TAIL[] PROGMEM = R"HTML(</table>
<form id="u">
<input type="file" id="f" accept=".bin">
<button id="b" type="submit" disabled>upload</button>
</form>
<hr>
<pre id="o">select an application image (*_app.bin), not the merged 0x0 image</pre>
<script>
const f=document.getElementById('f'),b=document.getElementById('b'),o=document.getElementById('o'),u=document.getElementById('u');
f.onchange=()=>{b.disabled=!f.files.length;o.textContent=f.files.length?f.files[0].name+'  '+(f.files[0].size/1048576).toFixed(2)+' MB':'';};
u.onsubmit=e=>{e.preventDefault();if(!f.files.length)return;
const d=new FormData();d.append('firmware',f.files[0]);
const x=new XMLHttpRequest();x.open('POST','/update');b.disabled=true;o.textContent='uploading 0%';
x.upload.onprogress=p=>{if(p.lengthComputable)o.textContent='uploading '+Math.round(p.loaded/p.total*100)+'%';};
x.onload=()=>{o.textContent=x.responseText;if(x.responseText.indexOf('OK')===0){o.textContent+='\nrebooting...';}else{b.disabled=false;}};
x.onerror=()=>{o.textContent='transfer error, retry';b.disabled=false;};
x.send(d);};
</script></body></html>)HTML";

void sendText(int code, const char* text)
{
  server->send(code, "text/plain", text);
}

const char* slotLabel(const esp_partition_t* p)
{
  return p ? p->label : "-";
}

void page()
{
  const esp_partition_t* running = esp_ota_get_running_partition();
  const esp_partition_t* next = esp_ota_get_next_update_partition(nullptr);
  slotSize = next ? next->size : 0u;

  String html;
  html.reserve(2048);
  html += FPSTR(PAGE_HEAD);

  html += F("<tr><td class=k>version</td><td>");
#ifdef ESPFC_VERSION
  html += ESPFC_VERSION_STR(ESPFC_VERSION);
#else
  html += F("unknown");
#endif
  html += F("</td></tr>");

  html += F("<tr><td class=k>running</td><td>");
  html += slotLabel(running);
  html += ' ';
  if (running) html += String(running->address, HEX);
  html += F("</td></tr>");

  html += F("<tr><td class=k>target</td><td>");
  html += slotLabel(next);
  html += ' ';
  if (next) html += String(next->address, HEX);
  html += F("</td></tr>");

  html += F("<tr><td class=k>slot size</td><td>");
  html += String(slotSize);
  html += F(" bytes</td></tr>");

  html += FPSTR(PAGE_TAIL);
  server->send(200, "text/html", html);
}

// record the reason here, the http reply is sent once from onDone
void fail(const char* why)
{
  failed = true;
  failReason = why;
  Update.abort();
}

void onUpload()
{
  HTTPUpload& up = server->upload();

  if (up.status == UPLOAD_FILE_START)
  {
    gotBytes = 0;
    failed = false;
    done = false;
    headerChecked = false;

    const esp_partition_t* target = esp_ota_get_next_update_partition(nullptr);
    slotSize = target ? target->size : 0u;
    if (!slotSize)
    {
      fail("ERR no ota slot");
      return;
    }
    if (!Update.begin(slotSize, U_FLASH))
    {
      fail("ERR begin");
    }
  }
  else if (up.status == UPLOAD_FILE_WRITE && !failed)
  {
    // first chunk carries the image header, so a merged image or a random file
    // is refused before anything reaches flash
    if (!headerChecked)
    {
      headerChecked = true;
      if (up.currentSize < APP_DESC_OFFSET + 4u)
      {
        fail("ERR short image");
        return;
      }
      if (up.buf[0] != 0xE9)
      {
        fail("ERR not an esp image");
        return;
      }
      uint32_t magic = 0;
      memcpy(&magic, up.buf + APP_DESC_OFFSET, sizeof(magic));
      if (magic != APP_DESC_MAGIC)
      {
        fail("ERR app image required, merged 0x0 image rejected");
        return;
      }
    }
    if (Update.write(up.buf, up.currentSize) != up.currentSize)
    {
      fail("ERR write");
      return;
    }
    gotBytes += up.currentSize;
  }
  else if (up.status == UPLOAD_FILE_END && !failed)
  {
    if (!Update.end(true))
    {
      fail(Update.errorString());
      return;
    }
    done = true;
    rebootAt = millis() + 2000;
  }
  else if (up.status == UPLOAD_FILE_ABORTED)
  {
    fail("ERR aborted");
  }
}

void onDone()
{
  if (done)
  {
    sendText(200, "OK rebooting");
  }
  else if (failed)
  {
    sendText(400, failReason ? failReason : Update.errorString());
  }
  else
  {
    sendText(400, "ERR no data");
  }
}

} // namespace

int OtaServer::start()
{
  if (active) return 1;
  if (server) return 0;

  WiFi.mode(WIFI_AP);
  WiFi.softAP("ESP-FC-OTA");

  server = new WebServer(80);
  server->on("/", HTTP_GET, page);
  server->on("/update", HTTP_POST, onDone, onUpload);
  server->onNotFound([]() { sendText(404, "ERR not found"); });
  server->begin();

  active = true;
  return 1;
}

bool OtaServer::isActive()
{
  return active;
}

int OtaServer::update()
{
  if (!active) return 0;
  server->handleClient();
  if (done && rebootAt && millis() > rebootAt)
  {
    rebootAt = 0;
    ESP.restart();
  }
  return 1;
}

} // namespace Espfc::Connect

#endif
