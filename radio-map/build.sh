#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
c=${BROWN:-brown}/core/src
lib=/Applications/SDR++Brown.app/Contents/Frameworks
mkdir -p build/map
flags=(-w -std=c++17 -O2 -DBROWN_MAP -mmacosx-version-min=15.0 -I"$c" -I"$c/imgui" -I"$c/implot" -I/opt/homebrew/include -dynamiclib -L"$lib" -lsdrpp_core -lsqlite3 -framework OpenGL -Wl,-rpath,@executable_path/../Frameworks)
for pair in signal-decoder:signal_decoder adsb:adsb_rx ais:ais_rx; do
  clang++ "${flags[@]}" "${pair%:*}/plugin.cpp" -o "build/map/${pair#*:}.dylib"
done
bash radio-map/link.sh
