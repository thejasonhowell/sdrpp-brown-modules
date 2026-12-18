# Rebuild v1.1

Use a clean extracted source archive on Apple Silicon with the November 23, 2026 SDR++ Brown app and the November 18, 2026 SDR++ 1.3.2 app in /Applications. Install Apple clang, CMake, Python 3, VOLK, FFTW, GLFW and fmt development headers. The archive supplies matching source directories at brown/ and standard/. For a Git checkout, follow the README to populate that directory. Run from the top of the source tree.

```sh
export MACOSX_DEPLOYMENT_TARGET=15.0
python3 release/build.py
(cd dsd-legacy && bash prepare.sh)
```

The DSD script uses the pinned source tarballs in dependencies/ when available and downloads the same revisions otherwise. Run it only in a fresh build folder. The versioned binary ZIP includes a manifest of SHA-256 hashes of its own binaries. A local rebuild can have different hashes. Use the manual installation method for local builds.

The first script runs synthetic tests and builds into build/brown and build/standard. The second builds dsd-legacy/dsd_legacy.dylib and runs the stress test. To package from a clean Git checkout, put the pinned dependency archives in dependencies/ and run `python3 release/package.py dist dependencies`. The source ZIP includes both sets of headers. The SDR++ apps and hardware drivers are separate downloads.
