#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
c=${BROWN:-brown}/core/src
lib=/Applications/SDR++Brown.app/Contents/Frameworks
out=build/advanced
mkdir -p "$out"
buildmodule(){
 name=$1; shift
 clang++ -std=c++17 -w -O2 -I$c -I$c/imgui -I$c/implot -I/opt/homebrew/include -dynamiclib -L"$lib" -lsdrpp_core -Wl,-rpath,@executable_path/../Frameworks -framework OpenGL "$@" -o "$out/$name.dylib"
}
deps=${DEPS:-dependencies}
buildmodule hd_radio advanced/hd.cpp -I"$deps/nrsc5/include" "$deps/hd-lib/src/libnrsc5_static.a" "$deps/hd-lib/faad2-prefix/lib/libfaad_hdc.a" -L/opt/homebrew/lib -lfftw3f -lrtlsdr -framework AudioToolbox -framework ImageIO -framework CoreGraphics -framework CoreFoundation
clang++ -std=c++17 -O2 -w -I$c/imgui -I"$deps/nrsc5/include" advanced/hd-test.cpp "$deps/hd-lib/src/libnrsc5_static.a" "$deps/hd-lib/faad2-prefix/lib/libfaad_hdc.a" -L/opt/homebrew/lib -lfftw3f -lrtlsdr -framework AudioToolbox -framework ImageIO -framework CoreGraphics -framework CoreFoundation -o "$out/hd-test"
"$out/hd-test"
