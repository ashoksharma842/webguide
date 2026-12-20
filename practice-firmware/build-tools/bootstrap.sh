#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p bin data downloads user
(curl -fsSL --retry 2 https://downloads.arduino.cc/arduino-cli/arduino-cli_latest_Linux_64bit.tar.gz | tar xz -C bin arduino-cli)& p1=$!
(curl -fsSL --retry 2 https://downloads.arduino.cc/packages/package_index.tar.bz2 | tar xj -C data package_index.json)& p2=$!
(curl -fsSL --retry 2 https://downloads.arduino.cc/libraries/library_index.tar.bz2 | tar xj -C data library_index.json)& p3=$!
(curl -fsSL --retry 2 https://espressif.github.io/arduino-esp32/package_esp32_index.json -o data/package_esp32_index.json)& p4=$!
for p in $p1 $p2 $p3 $p4; do wait "$p";done
python3 install-min.py
