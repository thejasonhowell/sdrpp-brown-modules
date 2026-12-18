#!/bin/bash
set -eu
c=../brown/core/src
lib=/Applications/SDR++Brown.app/Contents/Frameworks
clang++ -std=c++17 -O2 -w -I$c -I$c/imgui -I$c/implot -I/opt/homebrew/include -dynamiclib -L"$lib" -lsdrpp_core -Wl,-rpath,@executable_path/../Frameworks -framework OpenGL plugin.cpp -o "$1.dylib"
codesign --verify "$1.dylib"
