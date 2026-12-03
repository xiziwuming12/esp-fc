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
uint32_t rebootAt = 0;
size_t gotBytes = 0;

#define ESPFC_VERSION_STR_HELPER(x) #x
#define ESPFC_VERSION_STR(x) ESPFC_VERSION_STR_HELPER(x)

const char PAGE_HEAD[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="zh-CN"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP-FC 固件更新</title><style>
body{margin:0;font:15px/1.6 -apple-system,system-ui,sans-serif;background:#12131a;color:#e6e8ef}
.wrap{max-width:520px;margin:0 auto;padding:28px 20px}
h1{font-size:20px;margin:0 0 6px}p.sub{margin:0 0 22px;color:#8b90a3;font-size:13px}
.card{background:#1b1d26;border:1px solid #262a37;border-radius:14px;padding:18px}
.row{display:flex;justify-content:space-between;padding:6px 0;font-size:13px;color:#9aa0b4}
.row b{color:#e6e8ef;font-weight:600}
input[type=file]{width:100%;margin:14px 0;padding:10px;background:#12131a;border:1px dashed #39405a;border-radius:10px;color:#c9cede}
button{width:100%;padding:13px;border:0;border-radius:10px;background:#f0b429;color:#1a1205;font-size:15px;font-weight:700}
button:disabled{background:#3a3f4f;color:#7b8199}
.bar{height:8px;background:#262a37;border-radius:6px;overflow:hidden;margin:14px 0 6px}
.bar > i{display:block;height:100%;width:0;background:#f0b429;transition:width .2s}
.msg{font-size:13px;color:#9aa0b4;min-height:20px}
.warn{margin-top:18px;font-size:12px;color:#7b8199}
</style></head><body><div class="wrap">
<h1>ESP-FC 固件更新</h1><p class="sub">选择 espfc_esp32s3_*.bin 上传，写完后自动重启</p>
<div class="card">
<div class="row"><span>当前版本</span><b>)HTML";

const char PAGE_MID[] PROGMEM = R"HTML(</b></div>
<div class="row"><span>分区</span><b>双 app / OTA 模式</b></div>
<input id="f" type="file" accept=".bin"><button id="b" disabled>开始上传</button>
<div class="bar"><i id="p"></i></div><div class="msg" id="m">请选择文件</div>
</div>
<p class="warn">上传过程中请勿断电。中断只会使备用分区失效，原固件仍可正常启动。</p>
</div><script>
const f=document.getElementById('f'),b=document.getElementById('b'),p=document.getElementById('p'),m=document.getElementById('m');
f.onchange=()=>{if(f.files.length){b.disabled=false;m.textContent='已选择 '+f.files[0].name+'（'+(f.files[0].size/1048576).toFixed(2)+' MB）';}};
b.onclick=()=>{const fd=new FormData();fd.append('firmware',f.files[0]);
const x=new XMLHttpRequest();x.open('POST','/update');b.disabled=true;
x.upload.onprogress=e=>{if(e.lengthComputable){const k=Math.round(e.loaded/e.total*100);p.style.width=k+'%';m.textContent='上传中 '+k+'%';}};
x.onload=()=>{if(x.responseText.includes('OK')){p.style.width='100%';m.textContent='写入完成，正在重启…';}
else{p.style.width='0';b.disabled=false;m.textContent='失败：'+x.responseText;}};
x.onerror=()=>{b.disabled=false;m.textContent='网络中断，请重试';};
x.send(fd);};
</script></body></html>)HTML";

void sendResult(bool ok, const char* detail)
{
  String body;
  body.reserve(120);
  body += ok ? "OK " : "ERR ";
  body += detail;
  server->send(200, "text/plain", body);
}

void onUpload()
{
  HTTPUpload& up = server->upload();

  if (up.status == UPLOAD_FILE_START)
  {
    gotBytes = 0;
    failed = false;
    if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH))
    {
      failed = true;
    }
  }
  else if (up.status == UPLOAD_FILE_WRITE && !failed)
  {
    if (Update.write(up.buf, up.currentSize) != up.currentSize)
    {
      failed = true;
    }
    gotBytes += up.currentSize;
  }
  else if (up.status == UPLOAD_FILE_END)
  {
    if (!failed && Update.end(true))
    {
      done = true;
      rebootAt = millis() + 1500;
    }
    else
    {
      failed = true;
    }
  }
  else if (up.status == UPLOAD_FILE_ABORTED)
  {
    failed = true;
    Update.abort();
  }
}

void onDone()
{
  if (done)
  {
    sendResult(true, "rebooting");
  }
  else
  {
    sendResult(false, Update.errorString());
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
  server->on("/", HTTP_GET, []() {
    String html;
    html.reserve(4096);
    html += FPSTR(PAGE_HEAD);
    // report this build's own version, so the page can be used as a verification
    // signal after an OTA update instead of a hardcoded string
#ifdef ESPFC_VERSION
    html += ESPFC_VERSION_STR(ESPFC_VERSION);
#else
    html += "unknown";
#endif
    html += FPSTR(PAGE_MID);
    server->send(200, "text/html", html);
  });
  server->on("/update", HTTP_POST, onDone, onUpload);
  server->onNotFound([]() { server->send(404, "text/plain", "not found"); });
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
