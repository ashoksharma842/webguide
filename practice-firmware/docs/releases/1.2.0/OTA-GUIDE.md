# Web Guide Practice | Wi-Fi updates
**Release 1.2.0 • Classic ESP32-WROOM practice PCB only**

No server account, home Wi-Fi credentials, Arduino IDE network port, or port
forwarding is needed. I provide each compiled OTA file in this chat. The board
hosts its own password-protected update network only when you ask it to.

## First time only: flash the sketch by USB

1. Extract the source ZIP. Open `WebGuidePractice/WebGuidePractice.ino` in
   Arduino IDE. Keep its whole folder intact; the configured TFT library is
   included. Keep **H1 unplugged**. Power the board from the DevKit's USB only.
2. Use **esp32 by Espressif Systems 3.3.7**, board **ESP32 Dev Module** and the USB
   port. Use the **default 4 MB partition scheme** (commonly labelled **Default
   4MB with spiffs (1.2MB APP/1.5MB SPIFFS)**), not Huge APP / No OTA.
3. Upload by USB. Press reset normally. Check the bottom of the LCD for
   **USB BENCH 1.2.0**. Calibrate touch if prompted; calibration from 1.1.0
   is retained if you did not erase flash.

## Each later release: upload the compiled binary from a browser

1. **Download the new WebGuidePractice_…_OTA.bin from this chat before switching
   Wi-Fi**. On iPhone, save it to Files. Do not unzip the binary, and do not select
   a bootloader, partitions, merged binary, or firmware for the new S3 board.
2. With H1 unplugged and USB power on, hold the **physical CENTRE** button while
   pressing and releasing **EN/RESET**. Let go of CENTRE when the display says
   **OTA MODE**. Do not use the on-screen C button or the DevKit's BOOT button.
3. Join the **WG-OTA-…** Wi-Fi network using the password on the LCD, then open
   **http://192.168.4.1** in Safari or Chrome. This network has no internet; stay
   connected if the phone warns you about that. Only one client can connect.
4. Choose the downloaded OTA file and tap **Install firmware**. Keep USB
   connected while it uploads and verifies the image. After success, the board
   reboots, its Wi-Fi disappears, and normal **Manual** mode returns with PWM
   stopped. Check the version at the bottom of the LCD.

## First wireless check and recovery

- To try OTA now, upload the supplied **WebGuidePractice_1.2.0_OTA.bin** over
  Wi-Fi after the USB install. It is the same version, so success means the LED/
  screen cycle completes and 1.2.0 returns after reboot. This is not the USB installer.
- If the page won't open, use the full **http://** address and confirm you are
  still on the board's Wi-Fi. Open the page again on each new session: the
  password changes at each entry. If Wi-Fi times out after 10 minutes idle,
  enter OTA mode again using CENTRE + RESET.
- If an upload fails before completion, retry from the board's page. The active
  slot isn't switched unless the image is accepted. If a successfully installed
  build doesn't boot or has a functional bug, **recover by USB** using the
  known-good source. Automatic rollback was not enabled or tested.
- To leave maintenance mode without updating, press reset **without** holding
  CENTRE; don't reset mid-upload. Normal mode keeps Wi-Fi off; the four bench
  pots still work. During maintenance there is no jog or ADC loop and the screen
  shows **PWM OFF / CURRENT N/A**.
- This is a local bench updater, not an internet-facing or signed-update service.
  Use only firmware you trust from this chat.

Sources: Espressif [OTA Web Update](https://docs.espressif.com/projects/arduino-esp32/en/latest/ota_web_update.html)
and [Partition Table](https://docs.espressif.com/projects/arduino-esp32/en/latest/tutorials/partition_table.html).
