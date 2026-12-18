#!/bin/bash
set -eu
c=../brown/core/src
lib=/Applications/SDR++Brown.app/Contents/Frameworks
mkdir -p obj
clang -ffile-prefix-map="$PWD"=. -O2 -w -c mbelib/*.c
for file in mbelib/*.c; do mv "$(basename "$file" .c).o" obj/; done
export CPLUS_INCLUDE_PATH="$c:$PWD/itpp:$PWD/mbelib:$PWD/src:$c/imgui:$c/implot:../brown/decoder_modules/radio/src:/opt/homebrew/include"
printf '%s\n' src/main.cpp src/dsp/*.cpp | xargs -P4 -n1 sh -c 'clang++ -ffile-prefix-map="$PWD"=. -w -std=c++17 -O2 -c "$0" -o obj/$(basename "$0").o'
clang++ -dynamiclib obj/*.o itpp/itpp/libitpp_static.a -L"$lib" -lsdrpp_core -lvolk.3.3 -lfftw3.3 -framework Accelerate -Wl,-rpath,@executable_path/../Frameworks -o dsd_legacy.dylib
otool -L dsd_legacy.dylib
install_name_tool -change /usr/local/lib/libvolk.3.3.dylib @rpath/libvolk.3.3.dylib -change /opt/homebrew/opt/fftw/lib/libfftw3.3.dylib @rpath/libfftw3.3.dylib dsd_legacy.dylib
codesign --force --sign - dsd_legacy.dylib
