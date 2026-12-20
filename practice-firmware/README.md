# Web Guide Practice firmware

Recovered source snapshot **1.2.5** for the classic ESP32-WROOM practice board and 320×240 ILI9341 touchscreen. See [CHANGELOG](CHANGELOG.md) for changes and [archived release notes](docs/releases/).

**Bench only:** USB power, H1 unplugged. Not production motor firmware. Current and position are simulated by pots.

## Build and test

The usual setup for these snapshots is Arduino ESP32 core 3.3.7, **ESP32 Dev Module**, default 4 MB partition scheme. Open `WebGuidePractice/WebGuidePractice.ino` in Arduino IDE. See that release's notes for specifics.

Run `sh verification/run-tests.sh` on Linux if present. Later releases include optional Linux bootstrap tooling in `build-tools/`.

Only source, test code and documentation are tracked. Keep Wi-Fi credentials out of the repo.
