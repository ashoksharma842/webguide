// Web Guide original 320x240 UI, corrected for the ESP32-WROOM practice PCB.
// USB only. H1 must remain disconnected. This is not motor/field firmware.
#include <Arduino.h>
#include <esp_arduino_version.h>
#include "LCD.h"
#include "Control.h"
#include "BenchOTA.h"
#include "BenchSettings.h"
#include "UiIcons.h"
#include "SensorPick.h"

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
int selected = 1, centreGain = 1;
EdgeAlarm edgeAlarm;
SensorPick sensorPick;
void applySensorPick(int picked){if(picked)selected=picked;}
bool guideSaveFailed = false;
bool saveAttempted = false;
int activeGain() {
  return mode==Centre ? centreGain : BenchSettings::guide.profiles[indexFor(selected)].gain;
}
bool otaMode = false;
bool pwmOK = false, touchLocked = true, idleStarted = false;
int heldKey = -1, drawnHeld = -2;
uint32_t idleSince = 0;
bool touchManualHold = false, physicalManualHold = false;
uint32_t touchManualSince = 0, physicalManualSince = 0;
Drive commanded = {0, 0};
Sequencer sequencer;
int rawAdc[4] = {};
unsigned screenEpoch = 0;
bool showHomeStatus = true;
void paintHome();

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

int percent(int raw) { return adcPercent(raw); }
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
void drawBars(int a, int b, int measured, int centre, int ampsRaw) {
  static int prevEdge = -1, prevSelection = -1, prevCentre = -2, prevCur = -1, prevGain = -1;
  static int prevS1 = -1, prevS2 = -1;
  static unsigned previousEpoch = 0;
  if (previousEpoch != screenEpoch) {
    prevEdge=prevSelection=prevS1=prevS2=prevCur=prevGain=-1;
    prevCentre=-2;
    previousEpoch=screenEpoch;
  }
  char buf[20];
  const int s1Pct = percent(a), s2Pct = percent(b);
  const int p = percent(measured), c = percent(ampsRaw);
  const int gain=activeGain();
  if (s1Pct != prevS1 || selected != prevSelection) {
    snprintf(buf, sizeof buf, "%d%%", s1Pct);
    textAt(76, 90, 38, 16, selected != 2 ? TFT_CYAN : TFT_WHITE, buf);
    prevS1 = s1Pct;
  }
  if (s2Pct != prevS2 || selected != prevSelection) {
    snprintf(buf, sizeof buf, "%d%%", s2Pct);
    textAt(198, 90, 42, 16, selected != 1 ? TFT_CYAN : TFT_WHITE, buf);
    prevS2 = s2Pct;
  }
  int f = centre < 0 ? -1 : percent(centre);
  if (p != prevEdge || selected != prevSelection) {
    int len = width_per100(25) * p / 100;
    tft.fillRect(width_per100(21), height_per75(36), width_per100(60), 6, TFT_BLACK);
    if (selected == 3) {
      const int bx=160+(p-50)*2;
      tft.fillRect(159,height_per75(36),2,6,TFT_WHITE);
      tft.fillRect(bx-1,height_per75(36),3,6,TFT_RED);
    } else if (len) {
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

void drawMode(Key k, bool active) {
  const int x = width_per100(k == AutoKey ? 29 : k == ManualKey ? 45 : 61);
  const int y = height_per75(8), w = width_per100(12), h = height_per75(10);
  const uint16_t bg = active ? TFT_YELLOW : TFT_CYAN;
  tft.fillRoundRect(x,y,w,h,4,bg);
  ui::drawIcon(tft,k == AutoKey ? ui::Icon::Auto : k == ManualKey ? ui::Icon::Hand : ui::Icon::Centre,
               x+(w-24)/2,y+(h-24)/2,1,TFT_BLACK,bg);
}
void openManualSettings() {
  sensorPick.cancel();
  touchManualHold = physicalManualHold = false;
  touchLocked = true;
  idleStarted = false;
  heldKey = -1;
  writeDrive(sequencer.step(0, millis()));
  BenchSettings::open(tft);
}

void setMode(Mode next) {
  if (mode == next) return;
  mode = next;
  sensorPick.cancel();
  edgeAlarm.pending=false;
  if(next==Manual) {edgeAlarm.reset(); saveAttempted=false;}
  touchManualHold = physicalManualHold = false;
  touchLocked = true;
  idleStarted = false;
  heldKey = -1;
  writeDrive(sequencer.step(0, millis()));
}
void changeGain(int delta) {
  if(mode==Centre) { centreGain=clamp(centreGain+delta,0,gainMax);return; }
  if(mode!=Auto)return;
  auto& p=BenchSettings::guide.profiles[indexFor(selected)];
  int next=clamp(p.gain+delta,0,gainMax);
  if(next!=p.gain){p.gain=next;BenchSettings::guideDirty=true;}
}
void action(Key k) {
  switch (k) {
    case AutoKey: setMode(Auto); break;
    case ManualKey: setMode(Manual); break;
    case CentreKey: setMode(Centre); break;
    case SourceKey:
      if (mode == Centre) source = source == NamurPot ? PositionUnavailable : NamurPot;
      break;
    case LeftKey: changeGain(-1); break;
    case RightKey: changeGain(1); break;
    default: break;
  }
}
void readKeys() {
  const uint32_t now = millis();
  bool acceptedMode = false;
  int sensorPressed=0, sensorHeld=0;
  for (auto& k : physical) {
    bool raw = digitalRead(k.pin) == LOW;
    if (k.action == ManualKey && !raw) physicalManualHold = false;
    if (raw != k.raw) { k.raw = raw; k.changed = now; }
    if (k.stable != k.raw && uint32_t(now - k.changed) >= 25) {
      k.stable = k.raw;
      if (!k.stable || BenchSettings::screen != BenchSettings::Main) continue;
      if(k.action==S1Key || k.action==S2Key) {
        sensorPressed|=k.action==S1Key?1:2;
        continue;
      }
      bool isMode = k.action == ManualKey || k.action == AutoKey || k.action == CentreKey;
      if (!isMode || !acceptedMode) {
        if (k.action == ManualKey && mode == Manual) {
          physicalManualHold = true;
          physicalManualSince = now;
        }
        action(k.action);
      }
      if (isMode) acceptedMode = true;
    }
  }

  // Gather both debounced edges first; two keys in the same scan never
  // briefly select a single sensor or drive with its profile.
  for (const auto& k : physical)
    if(k.stable && k.raw) {
      if(k.action==S1Key)sensorHeld|=1;
      if(k.action==S2Key)sensorHeld|=2;
    }
  if(!acceptedMode && sensorPressed)
    applySensorPick(sensorPick.buttons(sensorPressed,sensorHeld,now));
  if (physicalManualHold && mode == Manual && BenchSettings::screen == BenchSettings::Main &&
      uint32_t(now - physicalManualSince) >= settingsHoldMs) {
    openManualSettings();
    return;
  }

  uint16_t x = 0, y = 0;
  bool valid = tft.getTouch(&x, &y);
  int hit = -1;
  if (valid && BenchSettings::screen == BenchSettings::Main) for (int i = 0; i < KeyCount; ++i) {
    if (keys[i].contains(x, y)) { hit = i; break; }
  }
  if (hit != ManualKey || mode != Manual || acceptedMode) touchManualHold = false;
  if (touchManualHold && uint32_t(now - touchManualSince) >= settingsHoldMs) {
    openManualSettings();
    return;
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
    if (BenchSettings::screen != BenchSettings::Main) {
      heldKey = -1;
      BenchSettings::tap(tft, x, y, rawAdc);
      if (BenchSettings::screen == BenchSettings::Main) paintHome();
    } else {
      heldKey = hit;
      if (hit == ManualKey && mode == Manual) {
        touchManualHold = true;
        touchManualSince = now;
      }
      if(hit==S1Key || hit==S2Key) {
        if(!sensorPressed && !sensorHeld) applySensorPick(sensorPick.touch(hit==S1Key?1:2,now));
      } else if(hit>=0) action(static_cast<Key>(hit));
    }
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
  BenchSettings::load();
  paintHome();
}

void paintHome() {
  ++screenEpoch;
  drawnHeld = -2;
  showHomeStatus = true;
  tft.fillScreen(TFT_BLACK);
  tft.setTextFont(1); // compact built-in font, no inherited FreeMono glyph widths
  height = tft.height(); width = tft.width();
  drawButtons(keys);
  textAt(2, 0, 40, 15, TFT_WHITE, "CUR");
  textAt(274, 0, 46, 15, TFT_WHITE, "GAIN");
}

void loop() {
  if (otaMode) { BenchOTA::run(); return; }
  rawAdc[0] = analogRead(sensor1);
  rawAdc[1] = analogRead(sensor2);
  rawAdc[2] = analogRead(nmr);
  rawAdc[3] = analogRead(current);
  readKeys();
  if (BenchSettings::screen != BenchSettings::Main) {
    writeDrive(sequencer.step(0, millis()));
    BenchSettings::live(tft, rawAdc);
    delay(2);
    return;
  }
  applySensorPick(sensorPick.poll(millis()));
  const auto& cfg = BenchSettings::config;
  const auto& guide = BenchSettings::guide;
  const auto& profile = guide.profiles[indexFor(selected)];
  int a = cfg.sensor[0].scale(rawAdc[0]), b = cfg.sensor[1].scale(rawAdc[1]);
  int n = cfg.sensor[2].scale(rawAdc[2]), c = rawAdc[3];
  int edge = guideReading(guide,selected,rawAdc,a,b);
  if(guide.material[0].ready()) a=guide.material[0].coverage(rawAdc[0]);
  if(guide.material[1].ready()) b=guide.material[1].coverage(rawAdc[1]);
  int jog = heldKey == LeftKey ? -1 : heldKey == RightKey ? 1 : 0;
  if(mode==Manual && BenchSettings::guideDirty && !saveAttempted && !touchLocked && !jog && !commanded.duty){
    saveAttempted=true;
    guideSaveFailed=!BenchSettings::saveGuide();
  }
  if(!BenchSettings::guideDirty) guideSaveFailed=false;
  int req=demand(mode,edge,n,source,activeGain(),jog);
  if(mode==Auto) {
    if(sensorPick.waiting()) {
      edgeAlarm.pending=false; // do not age a fault on a profile being changed
      req=0;
    } else req=edgeAlarm.gate(guideMissing(guide,selected,rawAdc),
                             guideRequest(profile,edge),millis());
  }
  else if(edgeAlarm.latched) req=0; // Only Manual acknowledges the edge alarm.

  req = BenchSettings::trip.gate(cfg, c, req);
  writeDrive(sequencer.step(req, millis()));

  static int lastAlarm = -1;
  const int alarm = !pwmOK ? 1 : BenchSettings::trip.latched ? 2 :
      edgeAlarm.latched ? 3 : guideSaveFailed ? 4 : 0;
  if (showHomeStatus || lastAlarm != alarm) {
    static const char* labels[]={"USB BENCH " WG_VERSION,"PWM ERROR","OVER CURRENT","EDGE LOST","GAIN NOT SAVED"};
    textAt(10,230,160,10,alarm ? TFT_RED : TFT_WHITE,labels[alarm]);
    lastAlarm=alarm;
    showHomeStatus=false;
  }
  static int lastMode = -1, lastSelected = -1, lastSource = -1;
  static unsigned lastEpoch = 0;
  const bool freshlyDrawn = lastEpoch != screenEpoch;
  lastEpoch = screenEpoch;
  if (freshlyDrawn || lastMode != mode) {
    drawMode(AutoKey, mode == Auto);
    drawMode(ManualKey, mode == Manual);
    drawMode(CentreKey, mode == Centre);
  }
  static bool lastDirty=false;
  if(freshlyDrawn || lastMode!=mode || lastDirty!=BenchSettings::guideDirty) {
    textAt(183,230,133,10,TFT_WHITE,mode==Manual?"HOLD HAND: SETTINGS":
           mode==Auto&&BenchSettings::guideDirty?"MANUAL TO SAVE GAIN":"");
    lastDirty=BenchSettings::guideDirty;
  }
  if (freshlyDrawn || lastSelected != selected) {
    displaySensor(1, selected != 2 ? TFT_CYAN : TFT_SILVER);
    displaySensor(2, selected != 1 ? TFT_CYAN : TFT_SILVER);
    textAt(137,69,49,10,TFT_CYAN,selected==3?"BOTH":"");
    char label[24];
    snprintf(label,sizeof label,"GP %d%%",percent(profile.target));
    textAt(132,136,70,12,TFT_WHITE,label);
  }
  if (freshlyDrawn || lastSource != source || lastMode != mode) {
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
  if (freshlyDrawn || uint32_t(now - lastDraw) >= 100) {
    drawBars(a, b, edge, source == NamurPot ? n : -1, c);
    lastDraw = now;
  }
  if (uint32_t(now - lastReport) >= 300) {
    Serial.printf("mode=%s profile=%d S1=%d S2=%d NMR=%d CUR_SIM=%d gain=%d request=%d%% DIR=%d PWM=%d/255%s\n",
        mode == Manual ? "MAN" : mode == Auto ? "AUTO" : "CENTRE", selected, rawAdc[0], rawAdc[1], rawAdc[2], c,
        activeGain(), req, commanded.direction, commanded.duty,
        mode == Centre && source == PositionUnavailable ? " FB_UNWIRED" : "");
    lastReport = now;
  }
  delay(2);
}
