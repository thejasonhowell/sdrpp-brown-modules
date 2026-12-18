#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
c=${BROWN:-brown}/core
deps=${DEPS:-dependencies}
lib=/Applications/SDR++Brown.app/Contents/Frameworks
mkdir -p build/advanced
flags=(-std=c++17 -O2 -w -I$c/src -I$c/src/imgui -I$c/src/implot -I/opt/homebrew/include -dynamiclib -L"$lib" -lsdrpp_core -Wl,-rpath,@executable_path/../Frameworks -framework OpenGL)
case "$1" in
voice) clang++ "${flags[@]}" -DDSD_USE_MBELIB -I$deps/dsdcc advanced/voice.cpp $deps/obj/*.o -framework AudioToolbox -o build/advanced/voice_monitor.dylib;;
m17) src=${BROWN:-brown}/decoder_modules/m17_decoder/src
clang++ "${flags[@]}" -I$src -I/opt/homebrew/include/codec2 -I$c/libcorrect/include $src/*.cpp $deps/m17/*.o -lvolk.3.3 -L/opt/homebrew/lib -lcodec2 -o build/advanced/m17_decoder.dylib
install_name_tool -change /usr/local/lib/libvolk.3.3.dylib @rpath/libvolk.3.3.dylib build/advanced/m17_decoder.dylib
codesign -f -s - build/advanced/m17_decoder.dylib;;
esac
