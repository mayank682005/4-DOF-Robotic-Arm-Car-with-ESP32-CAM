#include "esp_camera.h"
#include "esp_http_server.h"
#include <WiFi.h>


const char *WIFI_SSID = "YOUR_WIFI_NAME";
const char *WIFI_PASS = "YOUR_WIFI_PASSWORD";


#define LINK_TX 14
#define LINK_RX 15


#define PWDN_GPIO_NUM 32
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM 0
#define SIOD_GPIO_NUM 26
#define SIOC_GPIO_NUM 27
#define Y9_GPIO_NUM 35
#define Y8_GPIO_NUM 34
#define Y7_GPIO_NUM 39
#define Y6_GPIO_NUM 36
#define Y5_GPIO_NUM 21
#define Y4_GPIO_NUM 19
#define Y3_GPIO_NUM 18
#define Y2_GPIO_NUM 5
#define VSYNC_GPIO_NUM 25
#define HREF_GPIO_NUM 23
#define PCLK_GPIO_NUM 22

httpd_handle_t web_httpd = NULL;
httpd_handle_t stream_httpd = NULL;

static const char PAGE[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="en"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>Arm Car</title>
<style>
:root{--bg:#eef2f1;--ink:#14302c;--panel:#fff;--line:#c5d3cf;--accent:#0d6b5e;--accent-ink:#fff}
*{box-sizing:border-box;touch-action:manipulation;-webkit-user-select:none;user-select:none}
body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.4 system-ui,sans-serif}
main{max-width:640px;margin:0 auto;padding:12px}
img#cam{width:100%;display:block;background:#0b1513;border-radius:10px;aspect-ratio:4/3;object-fit:cover}
section{background:var(--panel);border:1px solid var(--line);border-radius:10px;padding:12px;margin-top:12px}
h2{font-size:1rem;margin:0 0 8px}
.pad{display:grid;grid-template-columns:repeat(3,72px);grid-template-rows:repeat(3,72px);gap:8px;justify-content:center}
button{border:1px solid var(--accent);background:var(--panel);color:var(--accent);font-size:1.4rem;border-radius:10px}
button:active,button.on{background:var(--accent);color:var(--accent-ink)}
button:focus-visible,input:focus-visible{outline:3px solid #f0b429;outline-offset:2px}
#up{grid-area:1/2}#lf{grid-area:2/1}#st{grid-area:2/2}#rt{grid-area:2/3}#dn{grid-area:3/2}
label{display:flex;justify-content:space-between;margin-top:10px;font-size:.95rem}
input[type=range]{width:100%;accent-color:var(--accent)}
</style></head><body><main>
<img id="cam" alt="Live camera view">
<section><h2>Drive</h2>
<div class="pad">
<button id="up" aria-label="Forward">&#9650;</button>
<button id="lf" aria-label="Turn left">&#9664;</button>
<button id="st" aria-label="Stop">&#9632;</button>
<button id="rt" aria-label="Turn right">&#9654;</button>
<button id="dn" aria-label="Backward">&#9660;</button></div>
<label>Speed <span id="spv">200</span></label>
<input id="sp" type="range" min="80" max="255" value="200"></section>
<section><h2>Arm</h2>
<div id="arm"></div></section>
</main>
<script>
const host=location.hostname;
document.getElementById('cam').src='http://'+host+':81/stream';
const send=(path)=>fetch(path).catch(()=>{});
// Drive: send repeatedly while held (the car stops if commands stop)
let timer=null;
function hold(id,c){
  const b=document.getElementById(id);
  const go=e=>{e.preventDefault();clearInterval(timer);send('/cmd?c='+c);
    timer=setInterval(()=>send('/cmd?c='+c),200);b.classList.add('on');};
  const stop=()=>{if(timer){clearInterval(timer);timer=null;send('/cmd?c=S');}b.classList.remove('on');};
  b.addEventListener('pointerdown',go);
  ['pointerup','pointerleave','pointercancel'].forEach(t=>b.addEventListener(t,stop));
}
hold('up','F');hold('dn','B');hold('lf','L');hold('rt','R');
document.getElementById('st').onclick=()=>send('/cmd?c=S');
const sp=document.getElementById('sp'),spv=document.getElementById('spv');
sp.oninput=()=>{spv.textContent=sp.value;send('/speed?v='+sp.value);};
// Arm sliders
const joints=[['Base rotation',90,0,180],['Shoulder',90,15,165],['Elbow',90,0,180],['Wrist',90,0,180],['Gripper',90,30,150]];
const arm=document.getElementById('arm');
joints.forEach((j,i)=>{
  const l=document.createElement('label');
  l.innerHTML=j[0]+' <span>'+j[1]+'&deg;</span>';
  const r=document.createElement('input');
  r.type='range';r.min=j[2];r.max=j[3];r.value=j[1];r.setAttribute('aria-label',j[0]);
  let last=0;
  r.oninput=()=>{l.lastChild.innerHTML=r.value+'&deg;';
    const n=Date.now();if(n-last>60){last=n;send('/arm?j='+i+'&a='+r.value);}};
  r.onchange=()=>send('/arm?j='+i+'&a='+r.value);
  arm.appendChild(l);arm.appendChild(r);
});
</script></body></html>
)rawliteral";


static esp_err_t index_handler(httpd_req_t *req) {
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, PAGE, HTTPD_RESP_USE_STRLEN);
}

static bool getParam(httpd_req_t *req, const char *key, char *out, size_t n) {
  char q[64];
  if (httpd_req_get_url_query_str(req, q, sizeof(q)) != ESP_OK) return false;
  return httpd_query_key_value(q, key, out, n) == ESP_OK;
}

static esp_err_t reply_ok(httpd_req_t *req) {
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  return httpd_resp_send(req, "OK", 2);
}

static esp_err_t cmd_handler(httpd_req_t *req) {
  char c[4];
  if (getParam(req, "c", c, sizeof(c)) && strchr("FBLRS", c[0])) {
    Serial1.printf("%c\n", c[0]);
  }
  return reply_ok(req);
}

static esp_err_t speed_handler(httpd_req_t *req) {
  char v[8];
  if (getParam(req, "v", v, sizeof(v))) {
    Serial1.printf("V%d\n", constrain(atoi(v), 0, 255));
  }
  return reply_ok(req);
}

static esp_err_t arm_handler(httpd_req_t *req) {
  char j[4], a[6];
  if (getParam(req, "j", j, sizeof(j)) && getParam(req, "a", a, sizeof(a))) {
    int ji = atoi(j), ai = atoi(a);
    if (ji >= 0 && ji <= 4) Serial1.printf("A%d,%d\n", ji, constrain(ai, 0, 180));
  }
  return reply_ok(req);
}

#define PART_BOUNDARY "123456789000000000000987654321"
static const char *STREAM_CT = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char *STREAM_BOUNDARY = "\r\n--" PART_BOUNDARY "\r\n";
static const char *STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

static esp_err_t stream_handler(httpd_req_t *req) {
  esp_err_t res = httpd_resp_set_type(req, STREAM_CT);
  if (res != ESP_OK) return res;
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  char part[64];
  while (true) {
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) { res = ESP_FAIL; break; }
    size_t hlen = snprintf(part, sizeof(part), STREAM_PART, fb->len);
    res = httpd_resp_send_chunk(req, STREAM_BOUNDARY, strlen(STREAM_BOUNDARY));
    if (res == ESP_OK) res = httpd_resp_send_chunk(req, part, hlen);
    if (res == ESP_OK) res = httpd_resp_send_chunk(req, (const char *)fb->buf, fb->len);
    esp_camera_fb_return(fb);
    if (res != ESP_OK) break;  
  }
  return res;
}

void startServers() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = 80;
  httpd_uri_t uris[] = {
    {"/", HTTP_GET, index_handler, NULL},
    {"/cmd", HTTP_GET, cmd_handler, NULL},
    {"/speed", HTTP_GET, speed_handler, NULL},
    {"/arm", HTTP_GET, arm_handler, NULL},
  };
  if (httpd_start(&web_httpd, &config) == ESP_OK) {
    for (auto &u : uris) httpd_register_uri_handler(web_httpd, &u);
  }
  config.server_port = 81;
  config.ctrl_port += 1;  
  httpd_uri_t stream_uri = {"/stream", HTTP_GET, stream_handler, NULL};
  if (httpd_start(&stream_httpd, &config) == ESP_OK) {
    httpd_register_uri_handler(stream_httpd, &stream_uri);
  }
}

void setup() {
  Serial.begin(115200);                                   
  Serial1.begin(9600, SERIAL_8N1, LINK_RX, LINK_TX);      

  camera_config_t cfg = {};
  cfg.ledc_channel = LEDC_CHANNEL_0;
  cfg.ledc_timer = LEDC_TIMER_0;
  cfg.pin_d0 = Y2_GPIO_NUM; cfg.pin_d1 = Y3_GPIO_NUM;
  cfg.pin_d2 = Y4_GPIO_NUM; cfg.pin_d3 = Y5_GPIO_NUM;
  cfg.pin_d4 = Y6_GPIO_NUM; cfg.pin_d5 = Y7_GPIO_NUM;
  cfg.pin_d6 = Y8_GPIO_NUM; cfg.pin_d7 = Y9_GPIO_NUM;
  cfg.pin_xclk = XCLK_GPIO_NUM; cfg.pin_pclk = PCLK_GPIO_NUM;
  cfg.pin_vsync = VSYNC_GPIO_NUM; cfg.pin_href = HREF_GPIO_NUM;
  cfg.pin_sccb_sda = SIOD_GPIO_NUM; cfg.pin_sccb_scl = SIOC_GPIO_NUM;
  cfg.pin_pwdn = PWDN_GPIO_NUM; cfg.pin_reset = RESET_GPIO_NUM;
  cfg.xclk_freq_hz = 20000000;
  cfg.pixel_format = PIXFORMAT_JPEG;
  cfg.frame_size = FRAMESIZE_QVGA;   
  cfg.jpeg_quality = 12;
  cfg.fb_count = 2;
  cfg.fb_location = CAMERA_FB_IN_PSRAM;
  cfg.grab_mode = CAMERA_GRAB_LATEST;

  if (esp_camera_init(&cfg) != ESP_OK) {
    Serial.println("Camera init failed");
    return;
  }

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED) { delay(400); Serial.print("."); }
  Serial.printf("\nOpen http://%s/\n", WiFi.localIP().toString().c_str());

  startServers();
}

void loop() {
  delay(1000);  
}
