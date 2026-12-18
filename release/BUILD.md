# Rebuild v1.0

Use a clean extracted source archive on Apple Silicon with the June 13, 2025 SDR++ Brown app in /Applications. Install Apple clang, CMake, Python 3, VOLK, FFTW, GLFW and fmt development headers. The archive supplies matching Brown source directories at brown/. For a Git checkout, follow the README to populate that directory. Run from the top of the source tree.

```sh
export MACOSX_DEPLOYMENT_TARGET=14.0
(cd signal-decoder && bash build.sh)
for pair in spectrum-tools:spectrum_tools cw:cw_reader sstv:sstv_rx pocsag:pocsag_rx ais:ais_rx adsb:adsb_rx acars:acars_rx wefax:wefax_rx wwv:wwv_rx
do
  (cd "${pair%:*}" && bash ../shared/build.sh "${pair#*:}")
done
(cd dsd-legacy && bash prepare.sh)
```

The DSD script uses the pinned source tarballs in dependencies/ when available and downloads the same revisions otherwise. Run it only in a fresh build folder. The versioned binary ZIP includes a manifest of SHA-256 hashes of its own binaries. A local rebuild can have different hashes. Use the manual installation method for local builds.
