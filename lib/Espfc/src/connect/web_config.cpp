// SPDX-License-Identifier: MIT
#include "connect/web_config.hpp"

#ifdef ESPFC_OTA

#include <Arduino.h>

#ifdef ESP32
#include <WebServer.h>
#include <WiFi.h>
#endif

#include "connect/cli.hpp"
#include "connect/msp.hpp"
#include "connect/msp_processor.hpp"
#include "hal/serial.hpp"
#include "stream/printer.hpp"
#include "stream/read_writable.hpp"

#include <string>

namespace Espfc::Connect {

namespace {

// one request/response at a time, the reply of the largest msp command fits twice
constexpr size_t BODY_MAX = 320;
constexpr size_t REPLY_MAX = 512;

// http only carries bytes as hex here, so a body can never be mangled by a
// content type guess or by an embedded zero
class HexStream : public Stream::ReadWritable
{
public:
    void clear()
    {
        _len = 0;
        _buf[0] = '\0';
    }

    size_t write(uint8_t c) override
    {
        if (_len >= REPLY_MAX) {
            return 0;
        }
        _buf[_len++] = static_cast<char>(c);
        _buf[_len] = '\0';
        return 1;
    }

    size_t write(const uint8_t *data, size_t len) override
    {
        size_t i = 0;
        for (; i < len && _len < REPLY_MAX; i++) {
            _buf[_len++] = static_cast<char>(data[i]);
        }
        _buf[_len] = '\0';
        return i;
    }

    int availableForWrite() override
    {
        return (int)(REPLY_MAX - _len);
    }
    void flush() override {}
    bool isTxFifoEmpty() override
    {
        return true;
    }

    int available() override
    {
        return 0;
    }
    int read() override
    {
        return -1;
    }
    size_t readMany(uint8_t *, size_t) override
    {
        return 0;
    }
    int peek() override
    {
        return -1;
    }

    void begin(const Hal::SerialDeviceConfig &) override {}
    void updateBaudRate(int) override {}

    const char *data() const
    {
        return _buf;
    }
    size_t length() const
    {
        return _len;
    }

private:
    char _buf[REPLY_MAX + 1];
    size_t _len = 0;
};

WebServer *server = nullptr;
MspProcessor *processor = nullptr;
HexStream sink;
uint8_t body[BODY_MAX];
bool active = false;

int hexVal(char c)
{
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

void sendHex(int code, const char *text)
{
    server->send(code, "text/plain", text);
}

// POST /msp, body is the request frame in hex, answer is the reply frame in hex
void onMsp()
{
    const String &in = server->arg("plain");
    const size_t n = in.length();
    if (n == 0 || n > BODY_MAX * 2 || (n & 1)) {
        sendHex(400, "ERR bad length");
        return;
    }

    size_t bytes = 0;
    for (size_t i = 0; i < n; i += 2) {
        const int hi = hexVal(in[i]);
        const int lo = hexVal(in[i + 1]);
        if (hi < 0 || lo < 0) {
            sendHex(400, "ERR bad hex");
            return;
        }
        body[bytes++] = (uint8_t)((hi << 4) | lo);
    }

    sink.clear();
    MspMessage msg;
    bool replied = false;
    for (size_t i = 0; i < bytes; i++) {
        if (!processor->parse((char)body[i], msg)) {
            continue;
        }
        if (!msg.isReady() || !msg.isCmd()) {
            continue;
        }
        MspResponse r;
        processor->processCommand(msg, r, sink);
        processor->sendResponse(r, sink);
        replied = true;
    }

    if (!replied) {
        sendHex(400, "ERR no complete frame");
        return;
    }

    static const char digits[] = "0123456789abcdef";
    char out[REPLY_MAX * 2 + 1];
    const size_t len = sink.length();
    for (size_t i = 0; i < len; i++) {
        const uint8_t b = (uint8_t)sink.data()[i];
        out[i * 2] = digits[b >> 4];
        out[i * 2 + 1] = digits[b & 0x0F];
    }
    out[len * 2] = '\0';
    sendHex(200, out);
}

// the whole ui lives in flash next to this file, no filesystem involved
const char PAGE[] PROGMEM = R"HTML(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>espfc-allinone config</title>
<style>
:root{--fg:#111;--dim:#666;--line:#ddd;--bg:#fff}
*{box-sizing:border-box}
body{font:13px/1.45 -apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif;margin:0;color:var(--fg);background:var(--bg)}
header{padding:10px 14px;border-bottom:1px solid var(--line);display:flex;align-items:baseline;gap:10px;flex-wrap:wrap}
h1{font-size:14px;margin:0;font-weight:600}
#link{font-size:12px;color:var(--dim)}
nav{display:flex;border-bottom:1px solid var(--line);overflow:auto}
nav button{flex:1 0 auto;font:inherit;padding:9px 14px;background:none;border:0;border-bottom:2px solid transparent;color:var(--dim)}
nav button.on{color:var(--fg);border-bottom-color:var(--fg);font-weight:600}
main{padding:12px 14px 60px;max-width:820px;margin:0 auto}
section{display:none}
section.on{display:block}
table{border-collapse:collapse;width:100%}
td,th{padding:3px 8px 3px 0;text-align:left;font-size:12px;border-bottom:1px solid #f0f0f0}
th{color:var(--dim);font-weight:500}
.k{color:var(--dim);width:38%}
.v{font-variant-numeric:tabular-nums}
.bar{display:flex;gap:8px;align-items:center;flex-wrap:wrap;margin:0 0 12px}
button.act{font:inherit;padding:6px 12px;border:1px solid #999;background:#fafafa;border-radius:4px}
button.act:active{background:#eee}
select,input[type=number],input[type=text]{font:inherit;padding:2px 4px;border:1px solid #bbb;border-radius:3px}
input[type=number]{width:52px}
#canvas{position:relative;border:1px solid var(--line);background:
 repeating-linear-gradient(to right,#f4f4f4 0 1px,transparent 1px 100%),
 repeating-linear-gradient(to bottom,#f4f4f4 0 1px,transparent 1px 100%);
 background-size:calc(100%/var(--c)) calc(100%/var(--r));height:calc(var(--r)*14px);margin:0 0 14px}
#canvas i{position:absolute;font-style:normal;font-size:9px;line-height:11px;padding:1px 2px;background:#e8eef7;border:1px solid #b9cbe4;color:#234;white-space:nowrap;transform:translateY(-1px)}
#osd td{padding:2px 6px 2px 0}
#osd tr.off td.nm{color:#aaa}
#osd td.nm{font-size:12px}
#log{font:12px/1.4 monospace;color:#333;white-space:pre-wrap;min-height:1.4em;margin:10px 0 0}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:0 18px}
@media(max-width:560px){.grid{grid-template-columns:1fr}}
</style></head><body>
<header><h1>espfc-allinone configurator</h1><span id="link">connecting...</span></header>
<nav>
<button data-t="st" class="on">状态</button>
<button data-t="osd">OSD</button>
<button data-t="cfg">设置</button>
<button data-t="dev">设备</button>
</nav>
<main>
<section id="st" class="on">
<div class="bar"><label><input type="checkbox" id="live" checked> 实时刷新</label><span id="err" style="color:#b00"></span></div>
<div class="grid">
<table>
<tr><td class="k">横滚</td><td class="v" id="s_roll">-</td></tr>
<tr><td class="k">俯仰</td><td class="v" id="s_pitch">-</td></tr>
<tr><td class="k">航向</td><td class="v" id="s_yaw">-</td></tr>
<tr><td class="k">电压</td><td class="v" id="s_vbat">-</td></tr>
<tr><td class="k">电流</td><td class="v" id="s_amps">-</td></tr>
</table>
<table>
<tr><td class="k">RSSI</td><td class="v" id="s_rssi">-</td></tr>
<tr><td class="k">循环时间</td><td class="v" id="s_loop">-</td></tr>
<tr><td class="k">CPU</td><td class="v" id="s_cpu">-</td></tr>
<tr><td class="k">解锁</td><td class="v" id="s_arm">-</td></tr>
<tr><td class="k">模式</td><td class="v" id="s_mode">-</td></tr>
</table>
</div>
<div id="log"></div>
</section>
<section id="osd">
<div class="bar">
<select id="vs"><option value="0">AUTO</option><option value="1">PAL</option><option value="2">NTSC</option><option value="3">HD</option></select>
<select id="un"><option value="0">公制</option><option value="1">英制</option><option value="2">混合</option></select>
<button class="act" id="save">保存</button>
<button class="act" id="reboot">重启</button>
<span id="osdinfo" style="color:var(--dim)"></span>
</div>
<div id="canvas"></div>
<table id="osd"></table>
<div id="log2" style="color:#333;white-space:pre-wrap;margin:10px 0 0"></div>
</section>
<section id="cfg">
<div class="bar">
<label>视频制式 <select id="vs2"><option value="0">AUTO</option><option value="1">PAL</option><option value="2">NTSC</option><option value="3">HD</option></select></label>
<label>单位 <select id="un2"><option value="0">公制</option><option value="1">英制</option><option value="2">混合</option></select></label>
<button class="act" id="apply">应用</button>
</div>
<p style="color:var(--dim);margin:0">改完点应用，再回 OSD 页点保存写入 flash。固件更新：在 CLI 里执行 <code>ota</code>，然后打开 192.168.4.1。</p>
<div id="log3" style="color:#333;white-space:pre-wrap;margin:10px 0 0"></div>
</section>
<section id="dev">
<table>
<tr><td class="k">固件版本</td><td class="v" id="d_ver">-</td></tr>
<tr><td class="k">变体</td><td class="v" id="d_var">-</td></tr>
<tr><td class="k">API</td><td class="v" id="d_api">-</td></tr>
<tr><td class="k">构建</td><td class="v" id="d_build">-</td></tr>
<tr><td class="k">机型名</td><td class="v" id="d_name">-</td></tr>
</table>
<p style="color:var(--dim);margin:14px 0 0">这个页面和 Betaflight Configurator 走同一套 MSP 命令，只是把串口换成了 http。CLI、PID、模式这些命令固件都实现了，页面还没加，用手机 App 或串口 CLI 调。</p>
</section>
</main>
<script>
const LOG=(id,t)=>{const e=document.getElementById(id);if(e)e.textContent=t;};
function hex2b(h){const n=h.length>>1,o=new Uint8Array(n);for(let i=0;i<n;i++)o[i]=parseInt(h.substr(i*2,2),16);return o;}
function b2hex(b){let s='';for(const x of b) s+=(x<16?'0':'')+x.toString(16);return s;}
function frame(cmd,p){p=p||[];let c=0;const f=[0x24,0x4D,0x3C,p.length,cmd&0xFF];c=(p.length^cmd);for(const x of p){f.push(x);c^=x;}f.push(c);return b2hex(f);}
async function msp(cmd,p){
  const r=await fetch('/msp',{method:'POST',headers:{'Content-Type':'text/plain'},body:frame(cmd,p)});
  if(!r.ok) throw new Error(await r.text());
  const b=hex2b((await r.text()).trim());
  if(b[0]!==0x24||b[1]!==0x4D||b[2]!==0x3E) throw new Error('bad reply');
  return b.slice(5,5+b[3]);
}
const u8=(b,i)=>b[i]||0;
const u16=(b,i)=>u8(b,i)|(u8(b,i+1)<<8);
const i16=(b,i)=>{const v=u16(b,i);return v>32767?v-65536:v;};
let ok=false;
async function ping(){
  try{await msp(1);ok=true;document.getElementById('link').textContent='online';}
  catch(e){ok=false;document.getElementById('link').textContent='offline '+e.message;}
}
// ---- status ----
const MODES=['ARM','ANGLE','HORIZON','MANUAL','RTH','POSHOLD','HEADFREE','PASSTHRU','FAILSAFE','AIRMODE','ACROTRAINER','ALTHOLD','GPSRESCUE'];
async function poll(){
  if(!document.getElementById('live').checked){setTimeout(poll,1000);return;}
  try{
    const [a,m,s]=await Promise.all([msp(108),msp(110),msp(101)]);
    document.getElementById('s_roll').textContent=(i16(a,0)/10).toFixed(1)+'°';
    document.getElementById('s_pitch').textContent=(i16(a,2)/10).toFixed(1)+'°';
    document.getElementById('s_yaw').textContent=i16(a,4)+'°';
    document.getElementById('s_vbat').textContent=(u16(m,7)/100).toFixed(2)+' V';
    document.getElementById('s_amps').textContent=(i16(m,5)/100).toFixed(2)+' A';
    document.getElementById('s_rssi').textContent=u16(m,3);
    document.getElementById('s_loop').textContent=u16(s,0)+' µs';
    document.getElementById('s_cpu').textContent=u16(s,11)+'%';
    const mask=u8(s,6)|(u8(s,7)<<8)|(u8(s,8)<<16)|(u8(s,9)<<24);
    document.getElementById('s_arm').textContent=(mask&1)?'已解锁':'未解锁';
    const list=MODES.filter((n,i)=>(mask>>i)&1);
    document.getElementById('s_mode').textContent=list.length?list.join(' '):'-';
    document.getElementById('err').textContent='';
  }catch(e){document.getElementById('err').textContent=e.message;}
  setTimeout(poll,600);
}
// ---- OSD ----
const NAMES=['RSSI','BATTERY','CROSSHAIRS','HORIZON','SIDEBARS','TIMER1','TIMER2','FLYMODE','CRAFT','THROTTLE','VTX','CURRENT','MAH','GPS SPD','SATS','ALT','ROLL P','PITCH P','YAW P','POWER','PROFILE','WARNINGS','CELL V','LON','LAT','DEBUG','PITCH','ROLL','USAGE','DISARMED','HOME DIR','HOME DIST','HEADING','VARIO','COMPASS','ESC TMP','ESC RPM','ETA','DATETIME','ADJ RANGE','CORE TMP','ANTI GRAV','G FORCE','MOTOR DIAG','LOG','FLIP','LQ','DIST','STICK L','STICK R','PILOT','RPM FREQ','RATE NAME','PID NAME','PROF NAME','RSSI DBM','RC CH','FRAME','EFFICIENCY','FLIGHTS','UP/DOWN','UPLINK','WH','AUX','READY','RSNR','GOGGLE V','VTX V','BITRATE','DELAY','SYS DIST','SYS LQ','GOGGLE DVR','VTX DVR','SYS WARN','VTX TMP','FAN','LAP CUR','LAP PREV','LAP BEST','DEBUG2','MSG0','MSG1','MSG2','MSG3','LIDAR','SERIAL TXT','BAT PROF','AIRSPEED'];
const N=NAMES.length;
let pos=[],cols=53,rows=20;
const PF=0x3800,ON=0x0800;
const px=p=>((p&31)|((p&1024)?32:0));
const py=p=>((p>>5)&31);
function drawCanvas(){
  const c=document.getElementById('canvas');
  c.style.setProperty('--c',cols);c.style.setProperty('--r',rows);
  let h='';
  for(let i=0;i<N;i++){
    const p=pos[i]||0; if(!(p&PF)) continue;
    const x=px(p),y=py(p);
    if(x>=cols||y>=rows) continue;
    h+='<i style="left:calc('+(x*100/cols)+'%);top:calc('+(y*100/rows)+'%)">'+NAMES[i].slice(0,6)+'</i>';
  }
  c.innerHTML=h;
}
function renderOsd(){
  let h='<tr><th>元素</th><th>显示</th><th>X</th><th>Y</th></tr>';
  for(let i=0;i<N;i++){
    const p=pos[i]||0,on=(p&PF)?'checked':'',x=px(p),y=py(p);
    h+='<tr id="r'+i+'" class="'+(on?'':'off')+'"><td class="nm">'+NAMES[i]+'</td>'+
       '<td><input type="checkbox" data-i="'+i+'" '+on+'></td>'+
       '<td><input type="number" min="0" max="'+(cols-1)+'" value="'+x+'" data-i="'+i+'" data-a="x"></td>'+
       '<td><input type="number" min="0" max="'+(rows-1)+'" value="'+y+'" data-i="'+i+'" data-a="y"></td></tr>';
  }
  document.getElementById('osd').innerHTML=h;
  drawCanvas();
}
function setPos(i,newp){
  pos[i]=newp;
  return msp(85,[i,newp&0xFF,(newp>>8)&0xFF,1]).then(()=>{
    const r=document.getElementById('r'+i);
    if(r){r.className=(newp&PF)?'':'off';
      r.querySelector('input[type=checkbox]').checked=!!(newp&PF);}
    drawCanvas();
  });
}
document.getElementById('osd').addEventListener('change',e=>{
  const t=e.target, i=+t.dataset.i;
  if(t.type==='checkbox'){
    let p=pos[i]||0;
    p=t.checked?(p|ON):(p&~PF);
    setPos(i,p).catch(x=>LOG('log2','写回失败: '+x.message));
  }else if(t.dataset.a){
    const v=Math.max(0,Math.min(t.dataset.a==='x'?cols-1:rows-1,+t.value||0));
    const p=pos[i]||ON;
    const np=(t.dataset.a==='x')?((p&~(31|1024))|(v&31)|(v>=32?1024:0)):((p&~(31<<5))|((v&31)<<5));
    setPos(i,np|((p&PF)||ON)).catch(x=>LOG('log2','写回失败: '+x.message));
  }
});
async function loadOsd(){
  try{
    await ping();
    const v=await msp(84);
    const cv=await msp(189).catch(()=>null);
    if(cv&&cv.length>=2){cols=cv[0];rows=cv[1];}else{cols=(v[1]===3)?53:30;rows=(v[1]===3)?20:(v[1]===2?13:16);}
    pos=[];
    for(let i=0;i<N;i++) pos.push(u16(v,10+i*2));
    document.getElementById('vs').value=v[1]||0;
    document.getElementById('un').value=v[2]||0;
    document.getElementById('vs2').value=v[1]||0;
    document.getElementById('un2').value=v[2]||0;
    renderOsd();
    const on=pos.filter(p=>p&PF).length;
    document.getElementById('osdinfo').textContent=cols+'x'+rows+' / '+on+' 项显示';
  }catch(e){LOG('log2','读取 OSD 失败: '+e.message);}
}
document.getElementById('save').onclick=async()=>{
  try{await msp(250);LOG('log2','已保存到 flash');}catch(e){LOG('log2','保存失败: '+e.message);}
};
document.getElementById('reboot').onclick=async()=>{
  LOG('log2','重启中...');await msp(68).catch(()=>{});setTimeout(()=>location.reload(),2500);
};
document.getElementById('apply').onclick=async()=>{
  const vs=+document.getElementById('vs2').value, un=+document.getElementById('un2').value;
  try{
    await msp(85,[0xFF,vs,un]);
    LOG('log3','已应用，画布 '+ (vs===3?'53x20':(vs===2?'30x13':'30x16')));
    document.getElementById('vs').value=vs;document.getElementById('un').value=un;
    setTimeout(loadOsd,300);
  }catch(e){LOG('log3','应用失败: '+e.message);}
};
// ---- device ----
async function loadDev(){
  try{
    const [api,varnt,ver,build,name]=await Promise.all([msp(1),msp(2),msp(3),msp(5).catch(()=>null),msp(10).catch(()=>null)]);
    document.getElementById('d_api').textContent=u8(api,0)+'.'+u8(api,1);
    document.getElementById('d_var').textContent=String.fromCharCode(varnt[0],varnt[1],varnt[2],varnt[3]);
    document.getElementById('d_ver').textContent=u8(ver,0)+'.'+u8(ver,1)+'.'+u8(ver,2);
    if(build) document.getElementById('d_build').textContent=new TextDecoder().decode(build).replace(/\0+$/,'');
    if(name) document.getElementById('d_name').textContent=new TextDecoder().decode(name).replace(/\0+$/,'');
  }catch(e){document.getElementById('d_ver').textContent='读取失败 '+e.message;}
}
// ---- switch ----
let loaded={};
document.querySelectorAll('nav button').forEach(b=>{
  b.onclick=()=>{
    document.querySelectorAll('nav button').forEach(x=>x.classList.toggle('on',x===b));
    document.querySelectorAll('section').forEach(s=>s.classList.toggle('on',s.id===b.dataset.t));
    const t=b.dataset.t;
    if(t==='osd'&&!loaded.osd){loaded.osd=1;loadOsd();}
    if(t==='dev'&&!loaded.dev){loaded.dev=1;loadDev();}
  };
});
ping().then(()=>{poll();loadOsd();loaded.osd=1;loadDev();loaded.dev=1;});
</script></body></html>)HTML";

} // namespace

// CLI over http: keeps the command interface reachable when the MSP/USB side is
// dead (wrong baud, CDC re-enumerating, board on WiFi only)
class TextSink : public Stream::Writable
{
public:
    size_t write(uint8_t c) override
    {
        _out += static_cast<char>(c);
        return 1;
    }
    size_t write(const uint8_t *buffer, size_t size) override
    {
        _out.append(reinterpret_cast<const char *>(buffer), size);
        return size;
    }
    int availableForWrite() override
    {
        return 512;
    }
    void flush() override {}
    bool isTxFifoEmpty() override
    {
        return true;
    }
    const std::string &str() const
    {
        return _out;
    }

private:
    std::string _out;
};

Model *g_cliModel = nullptr;

void onCli()
{
    if (!g_cliModel) {
        sendHex(503, "ERR no model");
        return;
    }
    // the body is a single line; the CLI needs '#' to enter cli mode and ctrl-d to leave
    String line = server->arg("plain");
    TextSink sink;
    Stream::Printer printer(sink);
    Cli shell(*g_cliModel);
    CliCmd cmd;
    shell.process('#', cmd, printer);
    for (size_t i = 0; i < line.length(); i++) {
        shell.process(line[i], cmd, printer);
    }
    shell.process('\n', cmd, printer);
    shell.process(0x04, cmd, printer);
    server->send(200, "text/plain", sink.str().c_str());
}

int WebConfig::start(Model &model)
{
    if (active) {
        return 1;
    }
    if (server) {
        return 0;
    }

    g_cliModel = &model;
    processor = new MspProcessor(model); // kept alive, the parser holds partial state

    WiFi.mode(WIFI_AP);
    WiFi.softAP("ESPFC-AIO-OTA");

    server = new WebServer(81);
    server->on("/", HTTP_GET, []() { server->send_P(200, "text/html", PAGE); });
    server->on("/msp", HTTP_POST, onMsp);
    server->on("/cli", HTTP_POST, onCli);
    server->on("/favicon.ico", HTTP_GET, []() { server->send(204, "text/plain", ""); });
    server->onNotFound([]() { sendHex(404, "ERR not found"); });
    server->begin();

    active = true;
    return 1;
}

bool WebConfig::isActive()
{
    return active;
}

int WebConfig::update()
{
    if (!active) {
        return 0;
    }
    server->handleClient();
    return 1;
}

} // namespace Espfc::Connect

#endif
