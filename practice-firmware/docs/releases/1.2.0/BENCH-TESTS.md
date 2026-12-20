# Web Guide Practice 1.2.0

Corrected version of Ashok's original Web Guide sketch for the ESP-WROOM-32
DevKit and 2.8-inch 320×240 ILI9341 resistive-touch practice PCB. **Not for the
new ESP32-S3 controller, a motor test, or field installation.**

## Upload

1. Extract the complete ZIP. Open `WebGuidePractice/WebGuidePractice.ino`
   in Arduino IDE. Keep the other sketch files and the `src` folder beside it.
   The correct TFT library and pin setup are already included. Do not install,
   replace, or edit your existing TFT_eSPI library.
2. Power the board only through the DevKit's USB. Leave H1 unplugged. No actuator
   or external supply. Do not hold S1 during reset or upload.
3. In Boards Manager use **esp32 by Espressif Systems**, tested with **3.3.7**.
   Select **ESP32 Dev Module** (classic ESP32, not S3), select the USB port,
   and upload with default flash/partition settings.
4. Tap the four marked corners on first boot. Calibration is stored separately
   from the original sketch; this firmware never formats SPIFFS. For a new
   calibration, hold the physical **MANUAL** button when resetting and release
   when the calibration screen appears. Serial Monitor: **115200 baud**.

## Bench checks

| Check | Expected |
|---|---|
| Boot into **M** | GPIO14 PWM duty **0/255** and GPIO26/27 low. |
| In **M**, hold on-screen **<**, lift, then hold **>** | 80% at GPIO14 while each arrow is held; lift or move off the arrow to stop. The two direction LEDs swap. A mode change clears the jog; a fresh press is required. |
| In **A**, select **S1** and turn S1 through its midpoint | PWM changes with ADC error; below the guidepoint IN1/GPIO26 goes high, above it IN2/GPIO27 goes high (original sketch's polarity). With the raw ADC around **2048 ± 24**, duty becomes zero and stays zero. |
| While still in **A**, tap **>** a few times with the pot off-centre | Right gain bar and number rise. Duty rises until saturated. Tap **<** down to zero: gain stays at zero with further taps and AUTO PWM stays off. Gain starts at 1 on reboot and is bounded 0–100. |
| Use physical S2, then turn S2 | S2 bracket highlights and S2 pot replaces S1 for automatic correction. |
| Select **C** with **NMR** showing | The NMR pot is the simulated centring input, with the same midpoint. The edge selection remains independent. Select **FB**: the lower display reads **FB N/A** and PWM is off, because GPIO34 isn't wired on this PCB. |
| Turn the **CRNT** pot | Left current bar moves. It is a simulated percentage, not measured amperes or protection. |

To confirm PWM, connect a scope/logic analyzer to **DevKit GPIO14** with its ground
on board GND: nominal **20 kHz** (50 µs period); manual jog is about **40 µs high**.
The practice board's H1 enable and direction signals are inverted by transistors;
the GPIO-side figures above are not H1 timing/polarity. On a reversal the sketch
commands both directions low and holds PWM off for at least 30 ms before energising
the opposite direction. This is only a bench behaviour, not a field reversal design.

Wi-Fi is deliberately off in normal mode; GPIO25 uses ADC2 for the CRNT pot. See OTA-GUIDE.md for maintenance mode.
It preserves the original screen structure, adds a live GAIN bar and labels
unavailable feedback rather than pretending a floating pin is connected.
The original files were not changed.

## Package

- `WebGuidePractice.ino`: one loop owns ADC, button/touch inputs and PWM.
- `LCD.cpp/.h`: original touch layout, bounded calibration data storage.
- `BenchOTA.cpp/.h` and `OtaImage.h`: maintenance mode and OTA image checks.
- `Control.h`: bounded correction and direction sequencing, used by the tests.
- `src/TFT`: bundled TFT_eSPI 2.5.43 (Bodmer), configured for this board,
  with its original license, a button color setter, and local include paths.
- `verification/`: optional desktop tests for control math and the full sketch
  with mock hardware. Run `sh verification/run-tests.sh` with a C++ compiler.

Build verification does not substitute for uploading and probing Ashok's board.
