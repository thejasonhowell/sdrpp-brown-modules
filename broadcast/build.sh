#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
c=${BROWN:-brown}/core/src
mkdir -p build/advanced
clang++ -O2 -w -std=c++17 -I$c -I$c/imgui -I$c/implot -I/opt/homebrew/include -dynamiclib -L/Applications/SDR++Brown.app/Contents/Frameworks -lsdrpp_core -Wl,-rpath,@executable_path/../Frameworks broadcast/plugin.cpp -o build/advanced/broadcast_survey.dylib
clang++ -std=c++17 -O2 broadcast/test.cpp -o build/advanced/survey-test
build/advanced/survey-test
