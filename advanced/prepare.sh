#!/bin/bash
# Run from project root after building DSD Legacy
set -eu
mkdir -p dependencies/{obj,m17} build/advanced
cp dsd-legacy/dsd_legacy.dylib build/advanced
git clone https://github.com/f4exb/dsdcc dependencies/dsdcc
git -C dependencies/dsdcc checkout f27b32d2df131ae3a376fe72d3fb880ae1f9ede1
(
cd dependencies/obj
clang -w -O2 -c ../../dsd-legacy/mbelib/*.c
sed -n '68,96p' ../dsdcc/CMakeLists.txt | awk '/cpp/{print "../dsdcc/"$1}' | xargs -P4 -n1 clang++ -std=c++17 -w -O2 -DDSD_USE_MBELIB -I../../dsd-legacy/mbelib -I../dsdcc -c
)
bash advanced/build.sh voice
(cd dependencies/m17 && clang -O2 -w -I../../brown/core/libcorrect/include -c ../../brown/core/libcorrect/src/convolutional/*.c)
bash advanced/build.sh m17
