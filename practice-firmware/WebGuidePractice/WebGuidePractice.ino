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
#include "HomeUi.h"

using namespace bench;
TFT_eSPI tft;
home::Display homeUi;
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
int selected = 1;
EdgeAlarm edgeAlarm;
SensorPick sensorPick;
void applySensorPick(int picked){if(BenchSettings::ekr.supports(picked))selected=picked;}
bool guideSaveFailed = false;
int activeGain() {
  return mode==Centre ? BenchSettings::centreGain : BenchSettings::guide.profiles[indexFor(selected)].gain;
}
bool otaMode = false;
bool pwmOK = false, touchLocked = true, idleStarted = false;
int heldKey = -1;
uint32_t idleSince = 0;
bool touchManualHold = false, physicalManualHold = false;
uint32_t touchManualSince = 0, physicalManualSince = 0;
Drive commanded = {0, 0};
Sequencer sequencer;
MotorTimer runTimer;
int rawAdc[4] = {};
bool homeRedraw = true;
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
  if(next==Manual) edgeAlarm.reset();
  touchManualHold = physicalManualHold = false;
  touchLocked = true;
  idleStarted = false;
  heldKey = -1;
  writeDrive(sequencer.step(0, millis()));
}
void changeGain(int delta) {
  if(mode!=Auto && mode!=Centre)return;
  const int before=activeGain(), next=clamp(before+delta,0,gainMax);
  if(next==before)return;
  // Bench outputs are quiesced before the flash write. On failure, keep
  // the old value instead of presenting a change that was not saved.
  writeDrive(sequencer.step(0,millis()));
  if(mode==Centre) guideSaveFailed=!BenchSettings::saveCentreGain(next);
  else {
    GuideConfig copy=BenchSettings::guide;
    copy.profiles[indexFor(selected)].gain=next;
    guideSaveFailed=!BenchSettings::saveGuide(copy);
  }
}
void action(Key k) {
  if(BenchSettings::demo) {
    if(k==ManualKey){
      BenchSettings::demo=0;heldKey=-1;touchManualHold=physicalManualHold=false;
      touchLocked=true;idleStarted=false;homeRedraw=true;
    }
    return;
  }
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
  const int hit=valid && BenchSettings::screen==BenchSettings::Main ? home::hit(x,y) : -1;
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
  homeUi.invalidate();
  homeRedraw=true;
}

void loop() {
  if (otaMode) { BenchOTA::run(); return; }
  rawAdc[0] = analogRead(sensor1);
  rawAdc[1] = analogRead(sensor2);
  rawAdc[2] = analogRead(nmr);
  rawAdc[3] = analogRead(current);
  readKeys();
  if (BenchSettings::screen != BenchSettings::Main) {
    runTimer.observe(0,millis(),0);
    writeDrive(sequencer.step(0, millis()));
    BenchSettings::live(tft, rawAdc);
    delay(2);
    return;
  }
  applySensorPick(sensorPick.poll(millis()));
  const auto& ekr=BenchSettings::ekr;
  selected=ekr.pick(selected);
  const auto& cfg = BenchSettings::config;
  const auto& guide = BenchSettings::guide;
  const auto& profile = guide.profiles[indexFor(selected)];
  int a = cfg.sensor[0].scale(rawAdc[0]), b = cfg.sensor[1].scale(rawAdc[1]);
  int n = cfg.sensor[2].scale(rawAdc[2]), c = rawAdc[3];
  int edge = guideReading(guide,selected,rawAdc,a,b);
  if(guide.material[0].ready()) a=guide.material[0].coverage(rawAdc[0]);
  if(guide.material[1].ready()) b=guide.material[1].coverage(rawAdc[1]);
  int jog = heldKey == LeftKey ? -1 : heldKey == RightKey ? 1 : 0;
  const bool centreUsesPot=mode==Centre && source==NamurPot;
  const int centreN=clamp(n+2048-(int(ekr.centre)*4095+50)/100,0,4095);
  int req=demand(mode,edge,centreN,source,activeGain(),jog);
  if(centreUsesPot && ekr.reverseCentre)req=-req;
  if(mode==Auto) {
    if(sensorPick.waiting()) {
      edgeAlarm.pending=false; // do not age a fault on a profile being changed
      req=0;
    } else req=edgeAlarm.gate(guideMissing(guide,selected,rawAdc),
                             (ekr.reverseAuto?-1:1)*guideRequest(profile,edge),millis());
  }
  else if(edgeAlarm.latched) req=0; // Only Manual acknowledges the edge alarm.

  req = BenchSettings::trip.gate(cfg, c, req);
  const int limit=travelLimit(ekr,adcPercent(n),req);
  // A directional travel stop allows movement away from the active end.
  if((limit==LeftLimit&&req<0)||(limit==RightLimit&&req>0))req=0;
  const uint32_t tick=millis(), maxRun=uint32_t(ekr.seconds)*1000;
  const int command=BenchSettings::demo?0:runTimer.gate(req);
  Drive proposed=sequencer.step(command,tick);
  runTimer.observe(pwmOK?proposed.direction:0,tick,maxRun);
  if(proposed.direction && !runTimer.gate(proposed.direction))proposed=sequencer.step(0,tick);
  writeDrive(proposed);

  const int alarm = BenchSettings::demo ? BenchSettings::demo :
      !pwmOK ? 1 : BenchSettings::trip.latched ? 2 : edgeAlarm.latched ? 3 :
      runTimer.latched ? RunTimeout : limit ? limit : guideSaveFailed ? 4 : 0;
  static int lastMode=-1,lastHeld=-2,lastAlarm=-1,lastSelection=-1,lastSource=-1;
  static uint32_t lastDraw=0,lastReport=0;
  const uint32_t now=millis();
  if(homeRedraw || mode!=lastMode || heldKey!=lastHeld || alarm!=lastAlarm ||
     selected!=lastSelection || source!=lastSource || uint32_t(now-lastDraw)>=100) {
    const int target1=goalForSensor(selected,1,profile.target,a,b);
    const int target2=goalForSensor(selected,2,profile.target,a,b);
    homeUi.draw(tft,{mode,selected,adcPercent(a),adcPercent(b),
        target1<0?-1:adcPercent(target1),target2<0?-1:adcPercent(target2),
        edge,profile.target,adcPercent(c),activeGain(),source==NamurPot?adcPercent(n):-1,
        heldKey,alarm,source==PositionUnavailable});
    homeRedraw=false;
    lastMode=mode;lastHeld=heldKey;lastAlarm=alarm;
    lastSelection=selected;lastSource=source;lastDraw=now;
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
