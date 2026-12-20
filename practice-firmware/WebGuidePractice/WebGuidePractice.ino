// Web Guide original 320x240 UI, corrected for the ESP32-WROOM practice PCB.
// USB only. H1 must remain disconnected. This is not motor/field firmware.
#include <Arduino.h>
#include <esp_arduino_version.h>
#include "LCD.h"
#include "Control.h"
#include "BenchOTA.h"

using namespace bench;
TFT_eSPI tft;
TFT_eSPI_Button keys[KeyCount];
int32_t height, width;
constexpr uint8_t in1 = 26, in2 = 27, pwm = 14, relay = 13;
constexpr uint8_t sensor1 = 32, sensor2 = 33, nmr = 35, current = 25;
constexpr uint32_t pwmHz = 20000;
constexpr int bits = 8;
struct PhysicalKey {
  int pin;
  Key action;
  bool raw, stable;
  uint32_t changed;
};
PhysicalKey physical[] = {
  {16, ManualKey, false, false, 0},
  {5, AutoKey, false, false, 0},
  {17, CentreKey, false, false, 0},
  {12, S1Key, false, false, 0},
  {22, S2Key, false, false, 0}
};
Mode mode = Manual;
Source source = NamurPot;
int selected = 1, gain = 1; // original start value; arrows adjust by one
bool otaMode = false;
bool pwmOK = false, touchLocked = true, idleStarted = false;
int heldKey = -1, drawnHeld = -2;
uint32_t idleSince = 0;
Drive commanded = {0, 0};
Sequencer sequencer;

void pwmWrite(int count) {
  if (!pwmOK) return;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pwm, count);
#else
  ledcWrite(0, count);
#endif
}

void writeDrive(Drive next) {
  if (!pwmOK) return;
  if (next.direction != commanded.direction) {
    pwmWrite(0); // blank enable before touching direction pins
    digitalWrite(in1, LOW);
    digitalWrite(in2, LOW);
    if (next.direction > 0) digitalWrite(in1, HIGH);
    if (next.direction < 0) digitalWrite(in2, HIGH);
  }
  if (next.direction != commanded.direction || next.duty != commanded.duty)
    pwmWrite(next.duty);
  commanded = next;
}

int percent(int raw) { return (clamp(raw, 0, 4095) * 100 + 2047) / 4095; }
void drawKey(Key k, uint16_t color, const char* label) {
  keys[k].setFillcolor(color);
  keys[k].drawButton(false, label);
}
void textAt(int x, int y, int w, int h, uint16_t ink, const char* str) {
  tft.fillRect(x, y, w, h, TFT_BLACK);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(ink, TFT_BLACK);
  tft.drawString(str, x, y, 1);
}
void drawBars(int a, int b, int centre, int ampsRaw) {
  static int prevEdge = -1, prevSelection = -1, prevCentre = -2, prevCur = -1, prevGain = -1;
  static int prevS1 = -1, prevS2 = -1;
  char buf[20];
  const int s1Pct = percent(a), s2Pct = percent(b);
  const int p = selected == 1 ? s1Pct : s2Pct, c = percent(ampsRaw);
  if (s1Pct != prevS1 || selected != prevSelection) {
    snprintf(buf, sizeof buf, "%d%%", s1Pct);
    textAt(76, 90, 38, 16, selected == 1 ? TFT_CYAN : TFT_WHITE, buf);
    prevS1 = s1Pct;
  }
  if (s2Pct != prevS2 || selected != prevSelection) {
    snprintf(buf, sizeof buf, "%d%%", s2Pct);
    textAt(198, 90, 42, 16, selected == 2 ? TFT_CYAN : TFT_WHITE, buf);
    prevS2 = s2Pct;
  }
  int f = centre < 0 ? -1 : percent(centre);
  if (p != prevEdge || selected != prevSelection) {
    int len = width_per100(25) * p / 100;
    tft.fillRect(width_per100(21), height_per75(36), width_per100(60), 6, TFT_BLACK);
    if (len) {
      int x = selected == 1 ? width_per100(46) - len : width_per100(56);
      tft.fillRect(x, height_per75(36), len, 6, TFT_RED);
    }
    prevEdge = p;
    prevSelection = selected;
  }
  if (f != prevCentre) {
    int maxW = width_per100(50);
    tft.fillRect(width_per100(26), height_per75(61), maxW, 12, TFT_DARKGREY);
    if (f > 0) tft.fillRect(width_per100(26), height_per75(61), maxW * f / 100, 12, TFT_RED);
    if (f < 0) snprintf(buf, sizeof buf, "FB N/A");
    else snprintf(buf, sizeof buf, "NMR %d%%", f);
    textAt(113, 210, 114, 17, TFT_WHITE, buf);
    prevCentre = f;
  }
  const int barHeight = height_per75(50), y = height_per75(5), barWidth = width_per100(4);
  if (c != prevCur) {
    int x = width_per100(4), fill = barHeight * c / 100;
    tft.fillRect(x, y, barWidth, barHeight, TFT_DARKGREY);
    if (fill) tft.fillRect(x, y + barHeight - fill, barWidth, fill, TFT_RED);
    snprintf(buf, sizeof buf, "%d", c);
    textAt(2, 177, 33, 16, TFT_WHITE, buf);
    prevCur = c;
  }
  if (gain != prevGain) {
    int x = width_per100(94), fill = barHeight * gain / 100;
    tft.fillRect(x, y, barWidth, barHeight, TFT_DARKGREY);
    if (fill) tft.fillRect(x, y + barHeight - fill, barWidth, fill, TFT_RED);
    snprintf(buf, sizeof buf, "%d", gain);
    textAt(287, 177, 33, 16, TFT_WHITE, buf);
    prevGain = gain;
  }
}

void setMode(Mode next) {
  if (mode == next) return;
  mode = next;
  touchLocked = true;
  idleStarted = false;
  heldKey = -1;
  writeDrive(sequencer.step(0, millis()));
}
void action(Key k) {
  switch (k) {
    case AutoKey: setMode(Auto); break;
    case ManualKey: setMode(Manual); break;
    case CentreKey: setMode(Centre); break;
    case S1Key: selected = 1; break;
    case S2Key: selected = 2; break;
    case SourceKey:
      if (mode == Centre) source = source == NamurPot ? PositionUnavailable : NamurPot;
      break;
    case LeftKey: if (mode != Manual) gain = clamp(gain - 1, 0, gainMax); break;
    case RightKey: if (mode != Manual) gain = clamp(gain + 1, 0, gainMax); break;
    default: break;
  }
}
void readKeys() {
  const uint32_t now = millis();
  bool acceptedMode = false;
  for (auto& k : physical) {
    bool raw = digitalRead(k.pin) == LOW;
    if (raw != k.raw) { k.raw = raw; k.changed = now; }
    if (k.stable != k.raw && uint32_t(now - k.changed) >= 25) {
      k.stable = k.raw;
      if (!k.stable) continue;
      bool isMode = k.action == ManualKey || k.action == AutoKey || k.action == CentreKey;
      if (!isMode || !acceptedMode) action(k.action);
      if (isMode) acceptedMode = true;
    }
  }

  uint16_t x = 0, y = 0;
  bool valid = tft.getTouch(&x, &y);
  int hit = -1;
  if (valid) for (int i = 0; i < KeyCount; ++i) {
    if (keys[i].contains(x, y)) { hit = i; break; }
  }
  // Discard a jog immediately if touch is lost or the finger slides away.
  // Require a clean lift before allowing another touchscreen command.
  if (!valid || (touchLocked && heldKey != hit)) heldKey = -1;
  if (!valid && tft.getTouchRawZ() < 150) {
    if (!idleStarted) { idleStarted = true; idleSince = millis(); }
    if (uint32_t(millis() - idleSince) >= 80) touchLocked = false;
    return;
  }
  idleStarted = false;
  if (valid && !touchLocked && !acceptedMode) {
    touchLocked = true;
    heldKey = hit;
    if (hit >= 0) action(static_cast<Key>(hit));
  }
}

void setup() {
  // Configure logic outputs before the TFT and its interactive calibration.
  digitalWrite(pwm, LOW); digitalWrite(in1, LOW); digitalWrite(in2, LOW); digitalWrite(relay, LOW);
  pinMode(pwm, OUTPUT); pinMode(in1, OUTPUT); pinMode(in2, OUTPUT); pinMode(relay, OUTPUT);
  digitalWrite(pwm, LOW); digitalWrite(in1, LOW); digitalWrite(in2, LOW); digitalWrite(relay, LOW);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  pwmOK = ledcAttach(pwm, pwmHz, bits);
#else
  pwmOK = ledcSetup(0, pwmHz, bits) > 0;
  if (pwmOK) ledcAttachPin(pwm, 0);
#endif
  pwmWrite(0);
  for (auto& k : physical) {
    pinMode(k.pin, INPUT_PULLUP);
    k.raw = k.stable = digitalRead(k.pin) == LOW; // ignore keys held at startup
  }
  Serial.begin(115200);
  Serial.println("WebGuidePractice " WG_VERSION " | USB bench | keep H1 unplugged");
  if (!pwmOK) Serial.println("PWM setup failed: outputs disabled");
  analogReadResolution(12);
  Serial.println("TFT init at 8 MHz");
  tft.init();
  tft.setRotation(3); // rotate 180 degrees, retain 320x240 landscape
  Serial.println("TFT init returned");
  // The physical Centre key is GPIO17 (not a boot-strapping pin).
  otaMode = physical[2].stable; // sampled before the TFT starts
  if (otaMode) { BenchOTA::start(tft); return; }
  Serial.println("Touch calibration: waiting if not saved");
  touch_calibrate(digitalRead(16) == LOW);
  Serial.println("Touch calibration returned");
  tft.fillScreen(TFT_BLACK);
  tft.setFreeFont(&FreeMono9pt7b);
  height = tft.height(); width = tft.width();
  drawButtons(keys);
  textAt(2, 0, 40, 15, TFT_WHITE, "CUR");
  textAt(274, 0, 46, 15, TFT_WHITE, "GAIN");
  textAt(81, 226, 174, 14, pwmOK ? TFT_WHITE : TFT_RED, pwmOK ? "USB BENCH " WG_VERSION : "PWM ERROR");
}

void loop() {
  if (otaMode) { BenchOTA::run(); return; }
  readKeys();
  int a = analogRead(sensor1), b = analogRead(sensor2), n = analogRead(nmr), c = analogRead(current);
  int edge = selected == 1 ? a : b;
  int jog = heldKey == LeftKey ? -1 : heldKey == RightKey ? 1 : 0;
  int req = demand(mode, edge, n, source, gain, jog);
  writeDrive(sequencer.step(req, millis()));

  static int lastMode = -1, lastSelected = -1, lastSource = -1;
  if (lastMode != mode) {
    drawKey(AutoKey, mode == Auto ? TFT_YELLOW : TFT_CYAN, "A");
    drawKey(ManualKey, mode == Manual ? TFT_YELLOW : TFT_CYAN, "M");
    drawKey(CentreKey, mode == Centre ? TFT_YELLOW : TFT_CYAN, "C");
  }
  if (lastSelected != selected) {
    displaySensor(1, selected == 1 ? TFT_CYAN : TFT_SILVER);
    displaySensor(2, selected == 2 ? TFT_CYAN : TFT_SILVER);
  }
  if (lastSource != source || lastMode != mode) {
    drawKey(SourceKey, TFT_GREEN, mode != Centre ? "F/N" : source == NamurPot ? "NMR" : "FB");
  }
  if (drawnHeld != heldKey) {
    drawKey(LeftKey, heldKey == LeftKey ? TFT_YELLOW : TFT_CYAN, "<");
    drawKey(RightKey, heldKey == RightKey ? TFT_YELLOW : TFT_CYAN, ">");
    drawnHeld = heldKey;
  }
  lastMode = mode; lastSelected = selected; lastSource = source;
  static uint32_t lastDraw = 0, lastReport = 0;
  uint32_t now = millis();
  if (uint32_t(now - lastDraw) >= 100) {
    drawBars(a, b, source == NamurPot ? n : -1, c);
    lastDraw = now;
  }
  if (uint32_t(now - lastReport) >= 300) {
    Serial.printf("mode=%s selected=S%d S1=%d S2=%d NMR=%d CUR_SIM=%d gain=%d request=%d%% DIR=%d PWM=%d/255%s\n",
        mode == Manual ? "MAN" : mode == Auto ? "AUTO" : "CENTRE", selected, a, b, n, c,
        gain, req, commanded.direction, commanded.duty,
        mode == Centre && source == PositionUnavailable ? " FB_UNWIRED" : "");
    lastReport = now;
  }
  delay(2);
}
