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
fetch(){
  git clone "https://github.com/$1.git" "dependencies/$2"
  git -C "dependencies/$2" checkout "$3"
}
fetch w1hkj/fldigi fldigi 61b97f4133c488063f3de1795c894d22d5032e8a
fetch merbanan/rtl_433 rtl_433 81c4bbb32b9cd7a5d35a7cc2da8e7b4f4a271265
fetch mutability/dump978 dump978 c7c4ad2f953692eadc5702aa8f059ea93fba2934
fetch theori-io/nrsc5 nrsc5 c88a859cb51822736993ec15de473b915a811c2d
cmake -S dependencies/rtl_433 -B dependencies/rtl-build -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DENABLE_SOAPYSDR=OFF
cmake --build dependencies/rtl-build -j4
cmake -S dependencies/nrsc5 -B dependencies/hd-lib -DBUILD_CLI=OFF -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build dependencies/hd-lib -j4
(cd dependencies/dump978 && make CFLAGS='-O2 -Ifec -Wno-single-bit-bitfield-constant-conversion' dump978 uat2text)
cp dependencies/rtl-build/src/rtl_433 dependencies/dump978/{dump978,uat2text} advanced/decode.py build/advanced/
bash advanced/compile.sh
