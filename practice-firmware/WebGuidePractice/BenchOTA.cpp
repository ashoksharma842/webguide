#include "BenchOTA.h"
#include "OtaImage.h"
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <esp_random.h>
#include <qrcode.h>

namespace {
WebServer web(80);
TFT_eSPI* tft;
char ssid[24], wifiKey[9], token[25];
size_t capacity = 0;
uint32_t lastActivity = 0, rebootAt = 0;
bool serving = false, rebootPending = false;
constexpr uint32_t timeoutMs = 10UL * 60 * 1000;
const IPAddress address(192,168,4,1), mask(255,255,255,0);
const char* fields[] = {"Content-Length", "Content-Type", "X-WG-Token"};

void banner(const char* line, uint16_t color) {
  tft->setTextFont(2);
  tft->setTextColor(color, TFT_BLACK);
  tft->fillRect(8, 182, 304, 50, TFT_BLACK);
  tft->setCursor(12, 184);
  tft->println(line);
}

void drawWifiQr(esp_qrcode_handle_t qr) {
  constexpr int left = 12, top = 55, quiet = 4, scale = 3;
  const int modules = esp_qrcode_get_size(qr);
  const int square = (modules + 2 * quiet) * scale;
  tft->startWrite();
  tft->fillRect(left, top, square, square, TFT_WHITE);
  for (int y = 0; y < modules; ++y)
    for (int x = 0; x < modules; ++x)
      if (esp_qrcode_get_module(qr, x, y))
        tft->fillRect(left + (x + quiet) * scale, top + (y + quiet) * scale,
                      scale, scale, TFT_BLACK);
  tft->endWrite();
}

void page() {
  lastActivity = millis();
  web.sendHeader("Cache-Control", "no-store");
  web.sendHeader("X-Content-Type-Options", "nosniff");
  web.sendHeader("Referrer-Policy", "no-referrer");
  web.sendHeader("X-Frame-Options", "DENY");
  String html;
  html.reserve(3200);
  html = R"HTML(<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Web Guide firmware update</title><style>
body{font:16px system-ui;background:#101820;color:#eef5f7;margin:0;padding:32px 18px}
main{max-width:480px;margin:auto} input,button,progress{display:block;width:100%;margin:18px 0;font:inherit}
button{background:#6de4c4;color:#101820;border:0;border-radius:8px;padding:12px;font-weight:700}
button:disabled{opacity:.55} code{white-space:nowrap} p{line-height:1.45}</style></head>
<body><main><h1>Web Guide OTA</h1><p>Practice board &middot; installed version )HTML" WG_VERSION R"HTML(</p>
<p>Keep USB power connected and H1 unplugged. Select only the WebGuidePractice OTA <code>.bin</code>.</p>
<input type="file" id="f" aria-label="Firmware file" accept=".bin">
<button type="button" id="go">Install firmware</button><progress id="p" max="100" value="0"></progress>
<p role="status" id="msg">Waiting for a file.</p>
<script>
const token=')HTML";
  html += token;
  html += R"HTML(';
const input=document.getElementById('f'),go=document.getElementById('go'),
 p=document.getElementById('p'),msg=document.getElementById('msg');
go.onclick=()=>{
 const file=input.files[0];
 if(!file || !/^WebGuidePractice_.*_OTA\.bin$/i.test(file.name)){
   msg.textContent='Choose the supplied WebGuidePractice versioned OTA .bin file.';return;
 }
 go.disabled=true;p.value=0;msg.textContent='Uploading. Leave USB connected.';
 const xhr=new XMLHttpRequest();
 xhr.open('POST','/update');
 xhr.setRequestHeader('Content-Type','application/octet-stream');
 xhr.setRequestHeader('X-WG-Token',token);
 xhr.upload.onprogress=e=>{
  if(e.lengthComputable)p.value=100*e.loaded/e.total;
  if(e.lengthComputable && e.loaded===e.total)msg.textContent='Verifying image. Leave USB connected.';
 };
 xhr.onload=()=>{
  if(xhr.status===200){p.value=100;msg.textContent=xhr.responseText;}
  else {msg.textContent=xhr.responseText || 'Update refused.';go.disabled=false;}
 };
 xhr.onerror=()=>{msg.textContent='Connection lost. Check the LCD before retrying.';go.disabled=false;};
 xhr.send(file);
};</script></main></body></html>)HTML";
  web.send(200, "text/html; charset=utf-8", html);
}
class FirmwareUpload final : public RequestHandler {
  const char* reply = "Use the firmware selection page on this board.";
  int status = 400;
  uint8_t header[ota::headerSize];
  size_t headerUsed = 0, expected = 0, written = 0;
  bool flashing = false;

  void fail(int code, const char* info) {
    if (flashing) Update.abort();
    flashing = false; status = code; reply = info;
  }
 public:
  bool canHandle(WebServer&, HTTPMethod method, const String& uri) override {
    return method == HTTP_POST && uri == "/update";
  }
  bool canRaw(WebServer&, const String& uri) override {return uri == "/update";}
  // canUpload remains false: this route accepts a raw binary body, not multipart.
  void raw(WebServer& s, const String&, HTTPRaw& req) override {
    switch (req.status) {
      case RAW_START: {
        if (flashing) Update.abort();
        headerUsed = written = 0;
        flashing = false; status = 0;
        if (rebootPending) { fail(409, "Update accepted. Wait for the board to reboot."); return; }
        if (s.header("X-WG-Token") != token) { fail(403, "Reopen this board's update page."); return; }
        if (s.header("Content-Type") != "application/octet-stream") {
          fail(415, "Select the raw OTA .bin file."); return;
        }
        expected = ota::parseLength(s.header("Content-Length").c_str(), capacity);
        if (!expected) fail(413, "File missing, invalid or larger than the OTA slot.");
        else lastActivity = millis();
        break;
      }
      case RAW_WRITE: {
        if (status) return;
        lastActivity = millis();
        uint8_t* p = req.buf;
        size_t n = req.currentSize;
        if (!flashing) {
          size_t take = min(n, sizeof header - headerUsed);
          memcpy(header + headerUsed, p, take);
          headerUsed += take; p += take; n -= take;
          if (headerUsed < sizeof header) return;
          if (!ota::isEsp32App(header, headerUsed)) {
            fail(422, "Not an ESP32 application image. Use the supplied OTA .bin.");
            return;
          }
          if (!Update.begin(expected, U_FLASH)) { fail(500, "Unable to open the spare OTA slot."); return; }
          flashing = true;
          banner("Installing. Do not unplug USB.", TFT_YELLOW);
          if (Update.write(header, sizeof header) != sizeof header) {
            fail(500, "Flash write failed. Old firmware remains selected."); return;
          }
          written = sizeof header;
        }
        if (n) {
          if (n > expected - written || Update.write(p, n) != n) {
            fail(500, "Flash write failed. Old firmware remains selected."); return;
          }
          written += n;
        }
        break;
      }
      case RAW_END:
        if (status) return;
        if (!flashing || written != expected || !Update.end(false)) {
          fail(422, "Image incomplete or invalid. Old firmware remains selected.");
          return;
        }
        flashing = false; status = 200; reply = "Firmware installed. The board will reboot into Manual.";
        rebootPending = true;
        rebootAt = millis();
        banner("Installed. Rebooting...", TFT_GREEN);
        break;
      case RAW_ABORTED:
        if (!rebootPending) {
          fail(400, "Upload interrupted. Retry from the update page.");
          banner("Upload interrupted. You can retry.", TFT_RED);
        }
        break;
    }
  }
  bool handle(WebServer& s, HTTPMethod, const String&) override {
    s.sendHeader("Cache-Control", "no-store");
    s.send(status ? status : 400, "text/plain; charset=utf-8", status ? reply : "No binary was received.");
    if (!rebootPending && status != 403) banner("No update installed. You can retry.", TFT_RED);
    status = 400; reply = "Use the firmware selection page on this board.";
    return true;
  }
};
} // namespace

void BenchOTA::start(TFT_eSPI& screen) {
  tft = &screen;
  tft->fillScreen(TFT_BLACK);
  tft->setTextFont(2);
  tft->setTextColor(TFT_WHITE, TFT_BLACK);
  tft->setCursor(12, 6);
  tft->println("WEB GUIDE   OTA MODE  " WG_VERSION);
  tft->setCursor(12, 30);
  tft->println("USB ON    H1 UNPLUGGED");
  const esp_partition_t* slot = esp_ota_get_next_update_partition(nullptr);
  if (!slot) { banner("No OTA slot. Reflash via USB.", TFT_RED); return; }
  capacity = slot->size;
  WiFi.persistent(false);
  if (!WiFi.mode(WIFI_AP)) { banner("Wi-Fi failed. Reset to retry.", TFT_RED); return; }
  const uint32_t c = esp_random(), d = esp_random(), e = esp_random();
  // Fresh eight-digit SoftAP password; never use an open or fixed network.
  // Distinct SSID prevents phones retrying the older, long saved password.
  snprintf(ssid, sizeof ssid, "WG-UPDATE-%04X", unsigned(ESP.getEfuseMac() & 0xffff));
  constexpr uint32_t codeCount = 90000000;
  constexpr uint32_t limit = (UINT32_MAX / codeCount) * codeCount;
  uint32_t sample;
  do { sample = esp_random(); } while (sample >= limit);
  snprintf(wifiKey, sizeof wifiKey, "%08lu", (unsigned long)(10000000 + sample % codeCount));
  snprintf(token, sizeof token, "%08lX%08lX%08lX", (unsigned long)c, (unsigned long)d, (unsigned long)e);
  if (!WiFi.softAPConfig(address, address, mask) || !WiFi.softAP(ssid, wifiKey, 6, 0, 1)) {
    WiFi.mode(WIFI_OFF);
    banner("Wi-Fi failed. Reset to retry.", TFT_RED); return;
  }
  const String ip = WiFi.softAPIP().toString();
  Serial.printf("Local OTA SSID: %s | password: %s | URL: http://%s\n", ssid, wifiKey, ip.c_str());
  // The SSID and password are generated above from ASCII letters/digits/hyphen
  // only, so no escaping is needed for the Wi-Fi QR format.
  char wifiPayload[64];
  const int len = snprintf(wifiPayload, sizeof wifiPayload,
                           "WIFI:T:WPA;S:%s;P:%s;;", ssid, wifiKey);
  esp_qrcode_config_t qr{drawWifiQr, 4, ESP_QRCODE_ECC_MED};
  const bool qrReady = len > 0 && size_t(len) < sizeof wifiPayload &&
      esp_qrcode_generate(&qr, wifiPayload) == ESP_OK;
  tft->setCursor(147, 55); tft->println(qrReady ? "Scan to join Wi-Fi" : "Join Wi-Fi manually");
  tft->setCursor(147, 78); tft->println(ssid);
  tft->setCursor(147, 99); tft->println("Wi-Fi password:");
  tft->setTextSize(2);
  tft->setCursor(147, 117); tft->println(wifiKey);
  tft->setTextSize(1);
  tft->setCursor(147, 154); tft->print("http://"); tft->println(ip);
  banner("Waiting for an update...", TFT_CYAN);
  web.collectHeaders(fields, sizeof fields / sizeof fields[0]);
  web.on("/", HTTP_GET, page);
  web.addHandler(new FirmwareUpload());
  web.onNotFound([](){web.send(404, "text/plain", "Use the update page at /.");});
  web.begin();
  lastActivity = millis();
  serving = true;
}
void BenchOTA::run() {
  if (rebootPending) {
    if (uint32_t(millis() - rebootAt) >= 1700) ESP.restart();
    delay(4);
    return;
  }
  if (serving) {
    web.handleClient();
    if (uint32_t(millis() - lastActivity) >= timeoutMs) {
      web.stop();
      WiFi.mode(WIFI_OFF);
      serving = false;
      banner("Wi-Fi timed out. Reset to retry.", TFT_YELLOW);
    }
  }
  delay(3);
}
