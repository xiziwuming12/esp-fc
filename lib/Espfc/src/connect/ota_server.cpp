// SPDX-License-Identifier: MIT
#include "Version.hpp"

#include "connect/ota_server.hpp"

#ifdef ESPFC_OTA

#include <Arduino.h>

#ifdef ESP32
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_ota_ops.h>
#include <esp_random.h>
#include <nvs.h>
#endif

namespace Espfc::Connect {

namespace {

WebServer *server = nullptr;
bool active = false;
bool done = false;
bool failed = false;
bool headerChecked = false;
const char *failReason = nullptr;
uint32_t rebootAt = 0;
// chunked upload session: keeps the ota handle open across http requests, so a
// dropped connection resumes from the last accepted offset instead of restarting
esp_ota_handle_t otaHandle = 0;
size_t otaOffset = 0;
size_t otaTotal = 0;
size_t gotBytes = 0;
size_t slotSize = 0;

// Upload authorization. The token lives in NVS, not in the image, so every board
// gets its own and a shared firmware file cannot be used to flash someone else's
// board on the same AP. Read it with `ota key`.
constexpr size_t OTA_KEY_LEN = 16;
uint8_t otaKey[OTA_KEY_LEN] = {};
bool otaKeyLoaded = false;

void loadOtaKey()
{
    if (otaKeyLoaded) {
        return;
    }
    nvs_handle_t nvs;
    size_t len = OTA_KEY_LEN;
    if (nvs_open("espfc", NVS_READWRITE, &nvs) == ESP_OK) {
        if (nvs_get_blob(nvs, "ota_key", otaKey, &len) != ESP_OK || len != OTA_KEY_LEN) {
            for (size_t i = 0; i < OTA_KEY_LEN; i++) {
                otaKey[i] = static_cast<uint8_t>(esp_random());
            }
            nvs_set_blob(nvs, "ota_key", otaKey, OTA_KEY_LEN);
            nvs_commit(nvs);
        }
        nvs_close(nvs);
    }
    otaKeyLoaded = true;
}

void otaKeyHex(char *out)
{
    loadOtaKey();
    constexpr char digits[] = "0123456789abcdef";
    for (size_t i = 0; i < OTA_KEY_LEN; i++) {
        out[2 * i] = digits[otaKey[i] >> 4];
        out[2 * i + 1] = digits[otaKey[i] & 15];
    }
    out[2 * OTA_KEY_LEN] = 0;
}

// constant time hex compare, no early exit on the first mismatching digit
bool authorized()
{
    if (!server->hasHeader("X-Espfc-Token")) {
        return false;
    }
    const String token = server->header("X-Espfc-Token");
    char expected[2 * OTA_KEY_LEN + 1];
    otaKeyHex(expected);
    if (token.length() != 2 * OTA_KEY_LEN) {
        return false;
    }
    uint8_t diff = 0;
    for (size_t i = 0; i < 2 * OTA_KEY_LEN; i++) {
        diff |= static_cast<uint8_t>(token[i] ^ expected[i]);
    }
    return diff == 0;
}

#define ESPFC_VERSION_STR_HELPER(x) #x
#define ESPFC_VERSION_STR(x) ESPFC_VERSION_STR_HELPER(x)

// ESP app binaries start with 0xE9 and carry esp_app_desc_t at offset 0x20,
// whose first word is 0xABCD5432. A merged image starts with the bootloader
// and fails the second test, which is how a wrong file gets rejected instead
// of bricking the app slot.
constexpr uint32_t APP_DESC_MAGIC = 0xABCD5432u;
constexpr size_t APP_DESC_OFFSET = 0x20;

const char PAGE_HEAD[] PROGMEM = R"HTML(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>espfc-allinone ota</title>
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
<h1>espfc-allinone / browser firmware update</h1>
<table>)HTML";

const char PAGE_TAIL[] PROGMEM = R"HTML(</table>
<form id="u">
<input type="text" id="t" placeholder="ota token, run: ota key" autocomplete="off" style="display:block;margin:0 0 8px;width:100%;font:inherit;padding:4px">
<input type="file" id="f" accept=".bin">
<button id="b" type="submit" disabled>upload</button>
</form>
<hr>
<pre id="o">select an application image (*_app.bin), not the merged 0x0 image</pre>
<script>
const f=document.getElementById('f'),b=document.getElementById('b'),o=document.getElementById('o'),u=document.getElementById('u');
const tk=document.getElementById('t');tk.value=localStorage.otaToken||'';
f.onchange=()=>{b.disabled=!f.files.length;o.textContent=f.files.length?f.files[0].name+'  '+(f.files[0].size/1048576).toFixed(2)+' MB':'';};
u.onsubmit=e=>{e.preventDefault();if(!f.files.length)return;
const d=new FormData();d.append('firmware',f.files[0]);
const t=document.getElementById('t');if(t.value)localStorage.otaToken=t.value;
const x=new XMLHttpRequest();x.open('POST','/update');x.setRequestHeader('X-Espfc-Token',localStorage.otaToken||'');b.disabled=true;o.textContent='uploading 0%';
x.upload.onprogress=p=>{if(p.lengthComputable)o.textContent='uploading '+Math.round(p.loaded/p.total*100)+'%';};
x.onload=()=>{o.textContent=x.responseText;if(x.responseText.indexOf('OK')===0){o.textContent+='\nrebooting...';}else{b.disabled=false;}};
x.onerror=()=>{o.textContent='transfer error, retry';b.disabled=false;};
x.send(d);};
</script></body></html>)HTML";

void sendText(int code, const char *text)
{
    server->send(code, "text/plain", text);
}

const char *slotLabel(const esp_partition_t *p)
{
    return p ? p->label : "-";
}

void page()
{
    const esp_partition_t *running = esp_ota_get_running_partition();
    const esp_partition_t *next = esp_ota_get_next_update_partition(nullptr);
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
    if (running) {
        html += String(running->address, HEX);
    }
    html += F("</td></tr>");

    html += F("<tr><td class=k>target</td><td>");
    html += slotLabel(next);
    html += ' ';
    if (next) {
        html += String(next->address, HEX);
    }
    html += F("</td></tr>");

    html += F("<tr><td class=k>slot size</td><td>");
    html += String(slotSize);
    html += F(" bytes</td></tr>");

    html += FPSTR(PAGE_TAIL);
    server->send(200, "text/html", html);
}

// record the reason here, the http reply is sent once from onDone
void fail(const char *why)
{
    failed = true;
    failReason = why;
    Update.abort();
}

void onUpload()
{
    HTTPUpload &up = server->upload();

    if (up.status == UPLOAD_FILE_START) {
        if (!authorized()) {
            fail("ERR unauthorized, pass X-Espfc-Token");
            return;
        }
        gotBytes = 0;
        failed = false;
        done = false;
        headerChecked = false;

        const esp_partition_t *target = esp_ota_get_next_update_partition(nullptr);
        slotSize = target ? target->size : 0u;
        if (!slotSize) {
            fail("ERR no ota slot");
            return;
        }
        if (!Update.begin(slotSize, U_FLASH)) {
            fail("ERR begin");
        }
    } else if (up.status == UPLOAD_FILE_WRITE && !failed) {
        // first chunk carries the image header, so a merged image or a random file
        // is refused before anything reaches flash
        if (!headerChecked) {
            headerChecked = true;
            if (up.currentSize < APP_DESC_OFFSET + 4u) {
                fail("ERR short image");
                return;
            }
            if (up.buf[0] != 0xE9) {
                fail("ERR not an esp image");
                return;
            }
            uint32_t magic = 0;
            memcpy(&magic, up.buf + APP_DESC_OFFSET, sizeof(magic));
            if (magic != APP_DESC_MAGIC) {
                fail("ERR app image required, merged 0x0 image rejected");
                return;
            }
        }
        if (Update.write(up.buf, up.currentSize) != up.currentSize) {
            fail("ERR write");
            return;
        }
        gotBytes += up.currentSize;
    } else if (up.status == UPLOAD_FILE_END && !failed) {
        if (!Update.end(true)) {
            fail(Update.errorString());
            return;
        }
        done = true;
        rebootAt = millis() + 2000;
    } else if (up.status == UPLOAD_FILE_ABORTED) {
        fail("ERR aborted");
    }
}

void onDone()
{
    if (done) {
        sendText(200, "OK rebooting");
    } else if (failed) {
        sendText(400, failReason ? failReason : Update.errorString());
    } else {
        sendText(400, "ERR no data");
    }
}

void statusHandler()
{
    String out = otaHandle ? "active " : "idle ";
    out += String(otaOffset);
    out += ' ';
    out += String(otaTotal);
    sendText(200, out.c_str());
}

void beginHandler()
{
    if (!authorized()) {
        sendText(401, "ERR unauthorized");
        return;
    }
    const size_t total = server->arg("total").toInt();
    const size_t offset = server->arg("offset").toInt();
    const esp_partition_t *target = esp_ota_get_next_update_partition(nullptr);
    if (!target || !total || total > target->size) {
        sendText(400, "ERR bad size");
        return;
    }
    if (otaHandle) // restart from scratch
    {
        esp_ota_abort(otaHandle);
        otaHandle = 0;
    }
    if (offset) {
        sendText(400, "ERR resume needs a live session");
        return;
    }
    if (esp_ota_begin(target, total, &otaHandle) != ESP_OK) {
        otaHandle = 0;
        sendText(500, "ERR ota begin");
        return;
    }
    otaOffset = 0;
    otaTotal = total;
    sendText(200, "OK begin");
}

void chunkUpload()
{
    HTTPUpload &up = server->upload();
    if (!otaHandle) {
        return;
    }
    if (up.status == UPLOAD_FILE_START) {
        return;
    }
    if (up.status == UPLOAD_FILE_WRITE) {
        if (esp_ota_write(otaHandle, up.buf, up.currentSize) != ESP_OK) {
            esp_ota_abort(otaHandle);
            otaHandle = 0;
            return;
        }
        otaOffset += up.currentSize;
    }
}

void chunkDone()
{
    if (!otaHandle) {
        sendText(400, "ERR no session");
        return;
    }
    String out = "OK ";
    out += String(otaOffset);
    sendText(200, out.c_str());
}

void endHandler()
{
    if (!authorized()) {
        sendText(401, "ERR unauthorized");
        return;
    }
    if (!otaHandle) {
        sendText(400, "ERR no session");
        return;
    }
    if (otaOffset != otaTotal) {
        sendText(400, "ERR incomplete");
        return;
    }
    if (esp_ota_end(otaHandle) != ESP_OK) {
        otaHandle = 0;
        sendText(500, "ERR ota end");
        return;
    }
    const esp_partition_t *target = esp_ota_get_next_update_partition(nullptr);
    if (!target || esp_ota_set_boot_partition(target) != ESP_OK) {
        otaHandle = 0;
        sendText(500, "ERR set boot");
        return;
    }
    otaHandle = 0;
    done = true;
    rebootAt = millis() + 2000;
    sendText(200, "OK rebooting");
}

} // namespace

void OtaServer::authToken(char *out, size_t len)
{
    if (len < 2 * OTA_KEY_LEN + 1) {
        if (len) {
            out[0] = 0;
        }
        return;
    }
    otaKeyHex(out);
}

int OtaServer::start()
{
    if (active) {
        return 1;
    }
    if (server) {
        return 0;
    }

    WiFi.mode(WIFI_AP);
    WiFi.softAP("ESPFC-AIO-OTA");

    server = new WebServer(80);
    server->on("/", HTTP_GET, page);
    server->on("/update", HTTP_POST, onDone, onUpload);
    server->on("/ota/status", HTTP_GET, statusHandler);
    server->on("/ota/begin", HTTP_POST, beginHandler);
    server->on("/ota/chunk", HTTP_POST, chunkDone, chunkUpload);
    server->on("/ota/end", HTTP_POST, endHandler);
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
    if (!active) {
        return 0;
    }
    server->handleClient();
    if (done && rebootAt && millis() > rebootAt) {
        rebootAt = 0;
        ESP.restart();
    }
    return 1;
}

} // namespace Espfc::Connect

#endif
