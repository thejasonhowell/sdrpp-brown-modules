set -e
c=../brown/core/src
lib=/Applications/SDR++Brown.app/Contents/Frameworks
clang++ -std=c++17 -O2 -w -I$c -I$c/imgui -I$c/implot -I/opt/homebrew/include -L$lib -lsdrpp_core -lsqlite3 -lvolk.3.3 -Wl,-rpath,$lib -framework OpenGL host.cpp -o host
DYLD_LIBRARY_PATH=$lib ./host
