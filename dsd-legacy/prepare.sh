#!/bin/bash
set -eu
# Run in a clean legacy/ directory beside ../brown at the revision in the README.
cp -R ../brown/decoder_modules/ch_extravhf_decoder/src .
python3 patch.py
curl -fsSL https://codeload.github.com/szechyjs/mbelib/tar.gz/9a04ed5c78176a9965f3d43f7aa1b1f5330e771f |tar xz
mv mbelib-9a04ed5c78176a9965f3d43f7aa1b1f5330e771f mbelib
curl -fsSL https://codeload.github.com/mmeidlinger/itpp/tar.gz/d29deaf7560ed84818a82aa2cc6e4b9337ee9017 |tar xz
mv itpp-d29deaf7560ed84818a82aa2cc6e4b9337ee9017 itpp
mv itpp/version itpp/version.txt
cmake -S itpp -B itpp -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DITPP_SHARED_LIB=OFF -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS="-std=c++14 -Wno-deprecated-declarations"
cmake --build itpp -j6
bash build.sh
bash stress.sh
