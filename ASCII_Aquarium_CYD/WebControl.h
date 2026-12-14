#pragma once

#include <WebServer.h>

// Local-only control surface for ASCII Aquarium v2.39.
// The browser receives the actual TFT sprite as downsampled RGB565 frames.
static const int WEB_PREVIEW_W = 160;
static const int WEB_PREVIEW_H = 120;
static const uint32_t WEB_PREVIEW_BYTES = WEB_PREVIEW_W * WEB_PREVIEW_H * 2;
static const uint32_t WEB_PREVIEW_CAPTURE_EVERY_N_FRAMES = 3;

static WebServer aquariumWebServer(80);
static bool aquariumWebServerStarted = false;
static uint16_t webPreviewPixels[WEB_PREVIEW_W * WEB_PREVIEW_H];
static volatile bool webPreviewReady = false;
static volatile uint32_t webPreviewFrameId = 0;

static const char AQUARIUM_WEB_CONTROL_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#07131c">
<title>ASCII Aquarium · Control</title>
<style>
:root{color-scheme:dark;--bg:#06111a;--panel:#0c1d29;--panel2:#102635;--line:#1d3b4b;--text:#e7f4fa;--muted:#8daab9;--cyan:#5ce6d0;--blue:#54bde8;--good:#55d6a3;--warn:#ffca73}
*{box-sizing:border-box}body{margin:0;background:radial-gradient(ellipse at 80% -20%,#12364a 0,transparent 46%),var(--bg);color:var(--text);font:15px/1.45 system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
main{max-width:1120px;margin:auto;padding:22px 18px 48px}.top{display:flex;justify-content:space-between;align-items:center;gap:16px;margin-bottom:18px}
h1{font-size:clamp(22px,4vw,32px);letter-spacing:.08em;margin:0}.sub{color:var(--muted);font-size:12px;letter-spacing:.14em}
.status{display:flex;align-items:center;gap:8px;border:1px solid var(--line);background:#0b202b;padding:8px 12px;border-radius:999px;color:var(--muted);font-size:12px}
.dot{width:8px;height:8px;border-radius:50%;background:#6c7d86}.dot.on{background:var(--good);box-shadow:0 0 12px #55d6a388}
.grid{display:grid;grid-template-columns:minmax(0,1.25fr) minmax(280px,.75fr);gap:16px}.stack{display:grid;gap:16px}
.card{background:linear-gradient(180deg,#102432,#0a1a25);border:1px solid var(--line);border-radius:18px;padding:18px;box-shadow:0 12px 34px #0003}
.card h2{font-size:15px;letter-spacing:.08em;text-transform:uppercase;margin:0 0 15px;color:#cce8f1}
.preview-wrap{background:#02080d;border:1px solid #183b4c;border-radius:13px;padding:10px}
.preview-head{display:flex;justify-content:space-between;align-items:center;color:var(--muted);font-size:11px;margin-bottom:8px}
#preview{display:block;width:100%;aspect-ratio:4/3;object-fit:contain;background:#000;border-radius:8px;image-rendering:pixelated}
.meta{display:flex;justify-content:space-between;gap:10px;color:var(--muted);font-size:12px;margin-top:10px}
.actions{display:flex;gap:10px;flex-wrap:wrap;margin-top:14px}
button{border:1px solid #286d72;background:linear-gradient(135deg,#155b61,#147b76);color:#eafffa;font-weight:700;border-radius:11px;padding:11px 15px;cursor:pointer}
button.secondary{background:#132c3a;border-color:#29495a;color:#cfe5ee}button:active{transform:translateY(1px)}
.control{display:grid;gap:8px;margin:13px 0}.label{display:flex;justify-content:space-between;gap:12px;color:#d8edf4;font-size:13px}
.value{color:var(--cyan);font-variant-numeric:tabular-nums;font-weight:700}
input[type=range]{width:100%;accent-color:var(--cyan)}select,input[type=color]{background:#081923;border:1px solid #294858;color:var(--text);border-radius:9px;padding:9px;min-height:40px}
select{width:100%}.row{display:grid;grid-template-columns:1fr 1fr;gap:12px}.toggle{display:flex;align-items:center;justify-content:space-between;padding:10px 0;border-bottom:1px solid #1a3442;color:#d8edf4;font-size:13px}
.toggle:last-child{border:0}.toggle input{width:19px;height:19px;accent-color:var(--cyan)}
.hint{color:var(--muted);font-size:12px;margin:8px 0 0}.pill{display:inline-flex;border:1px solid #285063;border-radius:999px;padding:4px 9px;color:#9bc7d6;font-size:11px}
hr{border:0;border-top:1px solid var(--line);margin:16px 0}
footer{color:#66899a;text-align:center;font-size:11px;margin-top:18px}
@media(max-width:760px){main{padding:16px 12px 36px}.grid{grid-template-columns:1fr}.top{align-items:flex-start}.status{white-space:nowrap}.card{padding:15px}.row{grid-template-columns:1fr 1fr}}
</style>
</head>
<body>
<main>
<header class="top">
 <div><div class="sub">LOCAL DEVICE INTERFACE · V1</div><h1>ASCII AQUARIUM</h1></div>
 <div class="status"><span class="dot" id="dot"></span><span id="connection">Connecting…</span></div>
</header>
<div class="grid">
 <section class="stack">
  <article class="card">
   <h2>Live tank · actual display</h2>
   <div class="preview-wrap">
    <div class="preview-head"><span>ESP32 TFT FRAME</span><span id="frameInfo">Waiting for frame</span></div>
    <canvas id="preview" width="160" height="120" aria-label="Live preview of the physical aquarium display"></canvas>
   </div>
   <div class="meta"><span id="deviceIp">Device IP: —</span><span id="rssi">Wi-Fi: —</span></div>
   <div class="actions">
    <button id="feed">✦ Feed fish</button><button class="secondary" id="respawn">↻ Randomize fish</button>
   </div>
   <p class="hint">Preview is sampled from the ESP32's rendered TFT buffer at approximately 3–6 frames per second, depending on board memory and Wi-Fi.</p>
  </article>
  <article class="card">
   <h2>Tank population</h2>
   <div class="control"><div class="label"><label for="fish">Fish population</label><span class="value" id="fishValue">16</span></div><input id="fish" type="range" min="6" max="36" step="1" value="16"></div>
   <div class="control"><div class="label"><label for="bubbles">Bubbles</label><span class="value" id="bubblesValue">10</span></div><input id="bubbles" type="range" min="0" max="50" step="1" value="10"></div>
   <div class="control"><div class="label"><label for="autoFeed">Automatic feeding</label></div><select id="autoFeed"><option value="0">Off</option><option value="1">1 time / hour</option><option value="2">2 times / hour</option><option value="4">4 times / hour</option><option value="6">6 times / hour</option><option value="12">12 times / hour</option><option value="60">60 times / hour</option></select></div>
  </article>
  <article class="card">
   <h2>Creatures</h2>
   <div class="row">
    <div class="control"><label for="octopus">Octopus · per hour</label><select id="octopus"><option>1</option><option>2</option><option>4</option><option>6</option><option selected>12</option><option>60</option></select></div>
    <div class="control"><label for="seahorse">Seahorse · per hour</label><select id="seahorse"><option>1</option><option selected>2</option><option>4</option><option>6</option><option>12</option><option>60</option></select></div>
    <div class="control"><label for="snail">Snail · per hour</label><select id="snail"><option value="0">Off</option><option>1</option><option selected>2</option><option>4</option><option>6</option><option>12</option><option>60</option></select></div>
    <div class="control"><label for="jellyfish">Jellyfish · per hour</label><select id="jellyfish"><option value="0">Off</option><option selected>1</option><option>2</option><option>4</option><option>6</option><option>12</option><option>60</option></select></div>
   </div>
   <p class="hint">Frequency values use the firmware's existing spawn schedule. A value of 0 disables snail or jellyfish appearances.</p>
  </article>
 </section>
 <section class="stack">
  <article class="card">
   <h2>Background scene</h2>
   <div class="control"><label for="background">Background style</label><select id="background"><option value="0">Classic black</option><option value="1" selected>Dithered gradient</option><option value="2">Smooth gradient</option><option value="3">Pixel flowers</option></select></div>
   <div class="control"><label for="bgColor">Gradient colour</label><input id="bgColor" type="color" value="#003b78"></div>
   <div class="toggle"><label for="bgRainbow">Rainbow background</label><input id="bgRainbow" type="checkbox"></div>
   <div class="toggle"><label for="autoSky">Automatic sky colours</label><input id="autoSky" type="checkbox"></div>
   <p class="hint">Background colour applies to gradient styles. Auto Sky uses the firmware's saved sunrise/day/sunset/night palette.</p>
  </article>
  <article class="card">
   <h2>Seaweed & environment</h2>
   <div class="control"><div class="label"><label for="sway">Sway speed</label><span class="value" id="swayValue">1.10×</span></div><input id="sway" type="range" min="0.25" max="2.5" step="0.05" value="1.10"></div>
   <div class="control"><div class="label"><label for="length">Seaweed length</label><span class="value" id="lengthValue">1.35×</span></div><input id="length" type="range" min="0.8" max="1.6" step="0.05" value="1.35"></div>
   <div class="control"><div class="label"><label for="randomness">Length variation</label><span class="value" id="randomnessValue">0.35</span></div><input id="randomness" type="range" min="0" max="0.5" step="0.05" value="0.35"></div>
  </article>
  <article class="card">
   <h2>Clock</h2>
   <div class="toggle"><label for="clockVisible">Show clock</label><input id="clockVisible" type="checkbox"></div>
   <div class="toggle"><label for="clock24">24-hour format</label><input id="clock24" type="checkbox"></div>
   <div class="control"><label for="clockStyle">Clock style</label><select id="clockStyle"><option value="0">Small text</option><option value="1">ASCII clock</option></select></div>
   <div class="control"><label for="timezone">Time zone</label><select id="timezone">
    <option value="0">UTC</option><option value="1">Hawaii</option><option value="2">Alaska</option><option value="3">Pacific</option><option value="4">Mountain</option><option value="5">Central</option><option value="6">Eastern</option><option value="12">UK</option><option value="13">Central Europe</option><option value="22" selected>China</option><option value="23">Japan</option><option value="24">Darwin</option><option value="25">Sydney</option>
   </select></div>
  </article>
  <article class="card">
   <h2>Lighting</h2>
   <div class="control"><div class="label"><label for="lcd">Screen brightness</label><span class="value" id="lcdValue">100%</span></div><input id="lcd" type="range" min="10" max="100" step="5" value="100"></div>
   <div class="toggle"><label for="ambientEnabled">Ambient RGB light</label><input id="ambientEnabled" type="checkbox"></div>
   <div class="control"><div class="label"><label for="ambient">Ambient brightness</label><span class="value" id="ambientValue">45%</span></div><input id="ambient" type="range" min="5" max="100" step="5" value="45"></div>
   <div class="row"><div class="control"><label for="ambientColor">Ambient colour</label><input id="ambientColor" type="color" value="#003b78"></div><div class="control"><label for="ambientRainbow">Colour mode</label><select id="ambientRainbow"><option value="0">Fixed colour</option><option value="1">Rainbow</option></select></div></div>
   <div class="toggle"><label for="lightSchedule">Use saved light schedule</label><input id="lightSchedule" type="checkbox"></div>
  </article>
 </section>
</div>
<footer>ASCII AQUARIUM · Runs on the ESP32 over your local Wi-Fi. No cloud service required.</footer>
</main>
<script>
const $=id=>document.getElementById(id);
const canvas=$('preview'),ctx=canvas.getContext('2d',{alpha:false});
let busyFrame=false,lastFrame=0,controlTimer=0;
function setText(id,value){$(id).textContent=value}
function postControl(values){
 const body=new URLSearchParams();
 Object.keys(values).forEach(k=>body.set(k,String(values[k])));
 return fetch('/api/control',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body}).then(r=>{if(!r.ok)throw new Error('Control request failed');return r.json()}).catch(e=>console.warn(e));
}
function bindRange(id,key,valueId,format){
 const el=$(id),label=$(valueId);
 const update=()=>{label.textContent=format?format(el.value):el.value;clearTimeout(controlTimer);controlTimer=setTimeout(()=>postControl({[key]:el.value}),90)};
 el.addEventListener('input',update);el.addEventListener('change',()=>postControl({[key]:el.value}));
}
bindRange('fish','fish','fishValue');bindRange('bubbles','bubbles','bubblesValue');
bindRange('sway','sway','swayValue',v=>Number(v).toFixed(2)+'×');
bindRange('length','length','lengthValue',v=>Number(v).toFixed(2)+'×');
bindRange('randomness','randomness','randomnessValue',v=>Number(v).toFixed(2));
bindRange('lcd','lcd','lcdValue',v=>v+'%');bindRange('ambient','ambient','ambientValue',v=>v+'%');
[['autoFeed','autoFeed'],['octopus','octopus'],['seahorse','seahorse'],['snail','snail'],['jellyfish','jellyfish'],['background','background'],['clockStyle','clockStyle'],['timezone','timezone']].forEach(([id,key])=>$(id).addEventListener('change',e=>postControl({[key]:e.target.value})));
[['bgRainbow','bgRainbow'],['autoSky','autoSky'],['clockVisible','clockVisible'],['clock24','clock24'],['ambientEnabled','ambientEnabled'],['lightSchedule','lightSchedule']].forEach(([id,key])=>$(id).addEventListener('change',e=>postControl({[key]:e.target.checked?1:0})));
$('bgColor').addEventListener('change',e=>postControl({bgColor:e.target.value}));
$('ambientColor').addEventListener('change',e=>postControl({ambientColor:e.target.value}));
$('ambientRainbow').addEventListener('change',e=>postControl({ambientRainbow:e.target.value}));
$('feed').addEventListener('click',()=>fetch('/api/action?action=feed',{method:'POST'}));
$('respawn').addEventListener('click',()=>fetch('/api/action?action=respawn',{method:'POST'}));
async function updateStatus(){
 try{
  const r=await fetch('/api/status?ts='+Date.now(),{cache:'no-store'});if(!r.ok)throw new Error('offline');
  const s=await r.json();$('dot').classList.add('on');setText('connection','ONLINE');setText('deviceIp','Device IP: '+s.ip);setText('rssi','Wi-Fi: '+s.rssi+' dBm');
  const set=(id,v)=>{const e=$(id);if(document.activeElement===e)return;if(e.type==='checkbox')e.checked=!!v;else e.value=v};
  set('fish',s.fish);setText('fishValue',s.fish);set('bubbles',s.bubbles);setText('bubblesValue',s.bubbles);
  set('autoFeed',s.autoFeed);set('octopus',s.octopus);set('seahorse',s.seahorse);set('snail',s.snail);set('jellyfish',s.jellyfish);
  set('background',s.background);set('bgRainbow',s.bgRainbow);set('autoSky',s.autoSky);set('bgColor',s.bgColor);
  set('sway',s.sway);setText('swayValue',Number(s.sway).toFixed(2)+'×');set('length',s.length);setText('lengthValue',Number(s.length).toFixed(2)+'×');
  set('randomness',s.randomness);setText('randomnessValue',Number(s.randomness).toFixed(2));
  set('clockVisible',s.clockVisible);set('clock24',s.clock24);set('clockStyle',s.clockStyle);set('timezone',s.timezone);
  set('lcd',s.lcd);setText('lcdValue',s.lcd+'%');set('ambientEnabled',s.ambientEnabled);set('ambient',s.ambient);setText('ambientValue',s.ambient+'%');set('ambientColor',s.ambientColor);set('ambientRainbow',s.ambientRainbow?1:0);set('lightSchedule',s.lightSchedule);
 }catch(e){$('dot').classList.remove('on');setText('connection','OFFLINE')}
}
function draw565(buffer){
 const bytes=new Uint8Array(buffer),img=ctx.createImageData(160,120),d=img.data;
 for(let i=0,p=0;i<bytes.length;i+=2,p+=4){
  const c=bytes[i]|(bytes[i+1]<<8),r=(c>>11)&31,g=(c>>5)&63,b=c&31;
  d[p]=(r<<3)|(r>>2);d[p+1]=(g<<2)|(g>>4);d[p+2]=(b<<3)|(b>>2);d[p+3]=255;
 }
 ctx.putImageData(img,0,0);
}
async function updateFrame(){
 if(!busyFrame){
  busyFrame=true;
  try{
   const r=await fetch('/api/frame?ts='+Date.now(),{cache:'no-store'});
   if(r.ok){const id=Number(r.headers.get('X-Frame-Id')||0);const data=await r.arrayBuffer();if(data.byteLength===38400){draw565(data);if(id!==lastFrame){lastFrame=id;setText('frameInfo','LIVE · frame '+id)}}}
  }catch(e){setText('frameInfo','Preview reconnecting…')}
  busyFrame=false;
 }
 setTimeout(updateFrame,250);
}
updateStatus();setInterval(updateStatus,2500);updateFrame();
</script>
</body>
</html>
)HTML";

static bool webControlHasArg(const char* name) {
  return aquariumWebServer.hasArg(name);
}

static int webControlInt(const char* name, int fallback) {
  return webControlHasArg(name) ? aquariumWebServer.arg(name).toInt() : fallback;
}

static float webControlFloat(const char* name, float fallback) {
  return webControlHasArg(name) ? aquariumWebServer.arg(name).toFloat() : fallback;
}

static bool webControlBool(const char* name, bool fallback) {
  if (!webControlHasArg(name)) return fallback;
  String value = aquariumWebServer.arg(name);
  value.toLowerCase();
  return value == "1" || value == "true" || value == "on" || value == "yes";
}

static String webControlColorHex(uint16_t color) {
  char out[8];
  snprintf(out, sizeof(out), "#%02X%02X%02X", rgb565R8(color), rgb565G8(color), rgb565B8(color));
  return String(out);
}

static uint16_t webControlParseColor(const String& value, uint16_t fallback) {
  String hex = value;
  if (hex.startsWith("#")) hex.remove(0, 1);
  if (hex.length() != 6) return fallback;
  char* end = nullptr;
  uint32_t rgb = strtoul(hex.c_str(), &end, 16);
  if (end == hex.c_str() || *end != '\0') return fallback;
  return rgb565From888((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);
}

static void webControlSendStatus() {
  char json[1100];
  String ip = WiFi.localIP().toString();
  snprintf(json, sizeof(json),
    "{\"connected\":%s,\"ip\":\"%s\",\"rssi\":%d,"
    "\"fish\":%d,\"bubbles\":%d,\"autoFeed\":%d,"
    "\"octopus\":%d,\"seahorse\":%d,\"snail\":%d,\"jellyfish\":%d,"
    "\"background\":%d,\"bgRainbow\":%s,\"autoSky\":%s,\"bgColor\":\"%s\","
    "\"sway\":%.2f,\"length\":%.2f,\"randomness\":%.2f,"
    "\"clockVisible\":%s,\"clock24\":%s,\"clockStyle\":%d,\"timezone\":%d,"
    "\"lcd\":%d,\"ambientEnabled\":%s,\"ambient\":%d,\"ambientColor\":\"%s\","
    "\"ambientRainbow\":%s,\"lightSchedule\":%s,\"frameId\":%lu}",
    wifiConnected ? "true" : "false", ip.c_str(), WiFi.RSSI(),
    fishTargetCount, bubbleTargetCount, autoFeedFrequency,
    octopusFrequency, seahorseFrequency, snailFrequency, jellyfishFrequency,
    (int)backgroundStyle, backgroundRainbowEnabled ? "true" : "false",
    autoSkyEnabled ? "true" : "false", webControlColorHex(backgroundGradientColor).c_str(),
    seaweedSwaySpeed, seaweedLength, seaweedLengthRandomness,
    clockVisible ? "true" : "false", clockUse24Hour ? "true" : "false",
    (int)clockDisplayStyle, timezoneIndex, lcdBacklightBrightness,
    ambientLightEnabled ? "true" : "false", ambientLightBrightness,
    webControlColorHex(ambientLightColor).c_str(),
    ambientLightRainbowEnabled ? "true" : "false",
    lightScheduleEnabled ? "true" : "false", (unsigned long)webPreviewFrameId);
  aquariumWebServer.sendHeader("Cache-Control", "no-store");
  aquariumWebServer.send(200, "application/json", json);
}

static void webControlHandleSettings() {
  bool changed = false;

  if (webControlHasArg("fish")) {
    fishTargetCount = clampVal(webControlInt("fish", fishTargetCount), MIN_FISH, MAX_FISH);
    applyFishPopulation();
    changed = true;
  }
  if (webControlHasArg("bubbles")) {
    bubbleTargetCount = clampVal(webControlInt("bubbles", bubbleTargetCount), MIN_BUBBLES, MAX_BUBBLES);
    applyBubblePopulation();
    changed = true;
  }
  if (webControlHasArg("autoFeed")) {
    autoFeedFrequency = normalizeAutoFeedFrequency(webControlInt("autoFeed", autoFeedFrequency));
    if (autoFeedFrequency <= 0) {
      nextAutoFeedMs = 0;
      autoFeedSprinkleActive = false;
    } else {
      nextAutoFeedMs = aquariumNowMs + AUTO_FEED_FIRST_DROP_MS;
      autoFeedSprinkleActive = false;
    }
    changed = true;
  }
  if (webControlHasArg("octopus")) {
    octopusFrequency = normalizeOctopusFrequency(webControlInt("octopus", octopusFrequency));
    if (!octopus.active) octopus.nextSpawnMs = 0;
    changed = true;
  }
  if (webControlHasArg("seahorse")) {
    seahorseFrequency = normalizeSeahorseFrequency(webControlInt("seahorse", seahorseFrequency));
    if (!seahorse.active) seahorse.nextSpawnMs = 0;
    changed = true;
  }
  if (webControlHasArg("snail")) {
    snailFrequency = normalizeCreatureFrequency(webControlInt("snail", snailFrequency));
    if (!snail.active) snail.nextSpawnMs = 0;
    changed = true;
  }
  if (webControlHasArg("jellyfish")) {
    jellyfishFrequency = normalizeCreatureFrequency(webControlInt("jellyfish", jellyfishFrequency));
    if (!jellyfish.active) jellyfish.nextSpawnMs = 0;
    changed = true;
  }
  if (webControlHasArg("background")) {
    int style = webControlInt("background", (int)backgroundStyle);
    if (style >= 0 && style < BACKGROUND_STYLE_COUNT) {
      backgroundStyle = (BackgroundStyle)style;
      if (autoSkyEnabled && !backgroundUsesGradientColor()) autoSkyEnabled = false;
      invalidateBackgroundGradientCache();
      applyAmbientLight();
      changed = true;
    }
  }
  if (webControlHasArg("bgColor")) {
    setBackgroundGradientColor(webControlParseColor(aquariumWebServer.arg("bgColor"), backgroundGradientColor));
    changed = true;
  }
  if (webControlHasArg("bgRainbow")) {
    setBackgroundRainbowEnabled(webControlBool("bgRainbow", backgroundRainbowEnabled));
    changed = true;
  }
  if (webControlHasArg("autoSky")) {
    setAutoSkyEnabled(webControlBool("autoSky", autoSkyEnabled));
    changed = true;
  }
  if (webControlHasArg("sway")) {
    seaweedSwaySpeed = clampVal(webControlFloat("sway", seaweedSwaySpeed), MIN_SWAY, MAX_SWAY);
    changed = true;
  }
  if (webControlHasArg("length")) {
    seaweedLength = clampVal(webControlFloat("length", seaweedLength), MIN_SEAWEED_LENGTH, MAX_SEAWEED_LENGTH);
    changed = true;
  }
  if (webControlHasArg("randomness")) {
    seaweedLengthRandomness = clampVal(webControlFloat("randomness", seaweedLengthRandomness),
                                       MIN_SEAWEED_LENGTH_RANDOMNESS, MAX_SEAWEED_LENGTH_RANDOMNESS);
    changed = true;
  }
  if (webControlHasArg("clockVisible")) {
    clockVisible = webControlBool("clockVisible", clockVisible);
    changed = true;
  }
  if (webControlHasArg("clock24")) {
    clockUse24Hour = webControlBool("clock24", clockUse24Hour);
    changed = true;
  }
  if (webControlHasArg("clockStyle")) {
    int style = webControlInt("clockStyle", (int)clockDisplayStyle);
    if (style >= 0 && style < CLOCK_STYLE_COUNT) {
      clockDisplayStyle = (ClockDisplayStyle)style;
      changed = true;
    }
  }
  if (webControlHasArg("timezone")) {
    timezoneIndex = clampVal(webControlInt("timezone", timezoneIndex), 0, TIMEZONE_COUNT - 1);
    if (clockUseInternetTime && wifiConnected) beginInternetTimeSync();
    changed = true;
  }
  if (webControlHasArg("lcd")) {
    lcdBacklightBrightness = clampVal(webControlInt("lcd", lcdBacklightBrightness),
                                      MIN_LCD_BACKLIGHT_BRIGHTNESS, MAX_LCD_BACKLIGHT_BRIGHTNESS);
    applyLcdBacklight();
    changed = true;
  }
  if (webControlHasArg("ambient")) {
    ambientLightBrightness = clampVal(webControlInt("ambient", ambientLightBrightness),
                                       MIN_AMBIENT_BRIGHTNESS, MAX_AMBIENT_BRIGHTNESS);
    applyAmbientLight();
    changed = true;
  }
  if (webControlHasArg("ambientColor")) {
    setAmbientLightColor(webControlParseColor(aquariumWebServer.arg("ambientColor"), ambientLightColor));
    changed = true;
  }
  if (webControlHasArg("ambientRainbow")) {
    setAmbientLightRainbowEnabled(webControlBool("ambientRainbow", ambientLightRainbowEnabled));
    changed = true;
  }
  if (webControlHasArg("ambientEnabled")) {
    setAmbientLightEnabled(webControlBool("ambientEnabled", ambientLightEnabled));
    changed = true;
  }
  if (webControlHasArg("lightSchedule")) {
    setLightScheduleEnabled(webControlBool("lightSchedule", lightScheduleEnabled));
    changed = true;
  }

  if (changed) markSettingsDirty();
  aquariumWebServer.send(200, "application/json", "{\"ok\":true}");
}

static void webControlHandleAction() {
  String action = aquariumWebServer.arg("action");
  if (action == "feed") {
    startAutoFeedSprinkle(aquariumNowMs);
  } else if (action == "respawn") {
    respawnFishPopulation();
  } else {
    aquariumWebServer.send(400, "application/json", "{\"ok\":false,\"error\":\"unknown action\"}");
    return;
  }
  aquariumWebServer.send(200, "application/json", "{\"ok\":true}");
}

static void webControlSendFrame() {
  if (!webPreviewReady) {
    aquariumWebServer.send(503, "text/plain", "Preview frame is not ready");
    return;
  }
  aquariumWebServer.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
  aquariumWebServer.sendHeader("X-Frame-Width", String(WEB_PREVIEW_W));
  aquariumWebServer.sendHeader("X-Frame-Height", String(WEB_PREVIEW_H));
  aquariumWebServer.sendHeader("X-Frame-Id", String((uint32_t)webPreviewFrameId));
  aquariumWebServer.setContentLength(WEB_PREVIEW_BYTES);
  aquariumWebServer.send(200, "application/octet-stream", "");
  WiFiClient client = aquariumWebServer.client();
  const uint8_t* data = reinterpret_cast<const uint8_t*>(webPreviewPixels);
  size_t remaining = WEB_PREVIEW_BYTES;
  while (remaining > 0 && client.connected()) {
    size_t chunk = remaining > 1024 ? 1024 : remaining;
    size_t written = client.write(data, chunk);
    if (written == 0) break;
    data += written;
    remaining -= written;
    yield();
  }
}

static void webControlInit() {
  aquariumWebServer.on("/", HTTP_GET, []() {
    aquariumWebServer.sendHeader("Cache-Control", "no-store");
    aquariumWebServer.send_P(200, "text/html; charset=utf-8", AQUARIUM_WEB_CONTROL_HTML);
  });
  aquariumWebServer.on("/api/status", HTTP_GET, webControlSendStatus);
  aquariumWebServer.on("/api/control", HTTP_POST, webControlHandleSettings);
  aquariumWebServer.on("/api/action", HTTP_POST, webControlHandleAction);
  aquariumWebServer.on("/api/frame", HTTP_GET, webControlSendFrame);
  aquariumWebServer.onNotFound([]() {
    aquariumWebServer.send(404, "text/plain", "Not found");
  });
}

void webControlCapturePreview(TFT_eSprite& surface, int globalY, int stripHeight) {
  if ((frameCount % WEB_PREVIEW_CAPTURE_EVERY_N_FRAMES) != 0) return;
  uint8_t* raw = reinterpret_cast<uint8_t*>(surface.getPointer());
  if (!raw) return;

  int firstY = max(globalY, 0);
  int lastY = min(globalY + stripHeight, SCREEN_H);
  for (int y = firstY; y < lastY; ++y) {
    if ((y & 1) != 0) continue;
    int localY = y - globalY;
    int outY = y / 2;
    for (int x = 0; x < SCREEN_W; x += 2) {
      uint16_t color;
      if (mainCanvasActualColorDepth == 16) {
        const uint16_t* pixels = reinterpret_cast<const uint16_t*>(raw);
        uint16_t storedColor = pixels[(size_t)localY * SCREEN_W + x];
        color = (uint16_t)((storedColor >> 8) | (storedColor << 8));
      } else {
        color = surface.readPixel(x, localY);
      }
      webPreviewPixels[(size_t)outY * WEB_PREVIEW_W + (x / 2)] = color;
    }
  }

  if (lastY >= SCREEN_H) {
    webPreviewReady = true;
    webPreviewFrameId++;
  }
}

static void webControlService(unsigned long now) {
  (void)now;
  if (wifiConnected && !aquariumWebServerStarted) {
    aquariumWebServer.begin();
    aquariumWebServerStarted = true;
    Serial.printf("[WEB] Control panel: http://%s/\n", WiFi.localIP().toString().c_str());
  }
  if (!wifiConnected && aquariumWebServerStarted) {
    aquariumWebServer.stop();
    aquariumWebServerStarted = false;
  }
  if (aquariumWebServerStarted) aquariumWebServer.handleClient();
}
