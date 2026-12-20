#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
g++ -Wall -Wextra -Werror -std=c++11 verification/control_test.cpp -o "$tmp/control"
"$tmp/control"
cp WebGuidePractice/WebGuidePractice.ino "$tmp/sketch.h"
g++ -Wall -Wextra -Werror -std=c++11 -I "$tmp" -I verification/mock -I WebGuidePractice verification/mock/sketch_test.cpp -o "$tmp/sketch"
"$tmp/sketch"
"$tmp/sketch" ota
if [ "$#" -ge 1 ]; then
    g++ -Wall -Wextra -Werror -std=c++11 verification/image_test.cpp -o "$tmp/image"
    "$tmp/image" "$1"
fi
