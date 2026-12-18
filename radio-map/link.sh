#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/map
python3 radio-map/embed.py
c=${BROWN:-brown}/core/src
clang++ -std=c++17 -w -O2 -mmacosx-version-min=15.0 -I"$c" -I"$c/imgui" -I"$c/implot" -Ibuild/map -I/opt/homebrew/include -fobjc-arc -dynamiclib radio-map/plugin.cpp radio-map/window.mm -framework Cocoa -framework WebKit -L/Applications/SDR++Brown.app/Contents/Frameworks -lsdrpp_core -Wl,-rpath,@executable_path/../Frameworks -o build/map/radio_map.dylib
