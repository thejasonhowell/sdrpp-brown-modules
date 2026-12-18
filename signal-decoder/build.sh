set -e
c=../brown/core/src
clang++ "$@" -std=c++17 -O2 -w -I$c -I$c/imgui -I$c/implot -I/opt/homebrew/include -dynamiclib -L/Applications/SDR++Brown.app/Contents/Frameworks -lsdrpp_core -lsqlite3 -Wl,-rpath,@executable_path/../Frameworks -Wno-deprecated-declarations plugin.cpp -o signal_decoder.dylib
