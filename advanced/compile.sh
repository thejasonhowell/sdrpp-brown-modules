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
buildmodule wspr_rx advanced/batch.cpp -DWSPR
buildmodule ism_rx advanced/batch.cpp -DISM
buildmodule uat_rx advanced/batch.cpp
deps=${DEPS:-dependencies}
inc=$deps/fldigi/src/include
LC_ALL=C sed '/^#include <config.h>/d' "$deps/fldigi/src/psk/pskvaricode.cxx" > "$out/varicode.cpp"
buildmodule text_modes -I"$inc" advanced/text.cpp "$out/varicode.cpp"
clang++ -w -std=c++17 -O2 -I"$inc" -I$c/imgui advanced/text-test.cpp "$out/varicode.cpp" -o "$out/test"
"$out/test"
buildmodule hd_radio advanced/hd.cpp -I"$deps/nrsc5/include" "$deps/hd-lib/src/libnrsc5_static.a" "$deps/hd-lib/faad2-prefix/lib/libfaad_hdc.a" -L/opt/homebrew/lib -lfftw3f -lrtlsdr -framework AudioToolbox -framework ImageIO -framework CoreGraphics -framework CoreFoundation
buildmodule rds_plus advanced/rds.cpp
clang++ -w -std=c++17 -O2 -I$c/imgui advanced/rds-test.cpp -o "$out/rds-test"
"$out/rds-test"
clang++ -std=c++17 -O2 -w -I$c/imgui -I"$deps/nrsc5/include" advanced/hd-test.cpp "$deps/hd-lib/src/libnrsc5_static.a" "$deps/hd-lib/faad2-prefix/lib/libfaad_hdc.a" -L/opt/homebrew/lib -lfftw3f -lrtlsdr -framework AudioToolbox -framework ImageIO -framework CoreGraphics -framework CoreFoundation -o "$out/hd-test"
"$out/hd-test"
clang++ -std=c++17 -w -O2 -DDSD_USE_MBELIB -I"$deps/dsdcc" -I$c/imgui advanced/voice-test.cpp "$deps"/obj/*.o -framework AudioToolbox -o "$out/voice-test"
"$out/voice-test"
