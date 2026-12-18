set -eu
c=../brown/core/src
lib=/Applications/SDR++Brown.app/Contents/Frameworks
export CPLUS_INCLUDE_PATH="$c:$PWD/itpp:$PWD/mbelib:$PWD/src:$c/imgui:$c/implot:../brown/decoder_modules/radio/src:/opt/homebrew/include"
clang++ -std=c++17 -w -O2 stress.cpp obj/ambe*.o obj/imbe*.o obj/mbelib.o obj/ecc.o obj/Hamming.cpp.o obj/dsd*.o itpp/itpp/libitpp_static.a -L"$lib" -lsdrpp_core -lvolk.3.3 -lfftw3.3 -framework Accelerate -Wl,-rpath,$lib -o stress
DYLD_LIBRARY_PATH=$lib ./stress
