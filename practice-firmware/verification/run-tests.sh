#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cp WebGuidePractice/BenchSettings.cpp WebGuidePractice/BenchSettings.h WebGuidePractice/Control.h WebGuidePractice/UiIcons.h WebGuidePractice/Guide.h WebGuidePractice/SensorPick.h WebGuidePractice/SensorDisplay.h WebGuidePractice/HomeUi.h WebGuidePractice/DisplayPrefs.h WebGuidePractice/EkrBench.h "$tmp"
cp WebGuidePractice/WebGuidePractice.ino "$tmp/sketch.h"
g++ -std=c++11 -Wall -Wextra -Werror -I "$tmp" -I verification/mock "$tmp/BenchSettings.cpp" verification/mock/test.cpp -o "$tmp/test"
"$tmp/test"
"$tmp/test" ota
g++ -std=c++11 -Wall -Wextra -Werror -I WebGuidePractice verification/ota_wifi_key_test.cpp -o "$tmp/wifi"
"$tmp/wifi"
