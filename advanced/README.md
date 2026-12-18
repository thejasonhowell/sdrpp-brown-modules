# Advanced decoders for Brown 1.2.1, November 23, 2026

Source builds for Apple Silicon. Use the pinned Brown Git checkout and build DSD Legacy as described in the main README and release/BUILD.md. Install Homebrew codec2. Run `bash advanced/prepare.sh` from the repository root. The scripts use [DSDcc](https://github.com/f4exb/dsdcc) with mbelib and Brown's M17 source with libcorrect and Codec2. Keep these dependencies installed. See the upstream projects for licenses.

* **Radio → DSD Legacy** uses the existing conventional P25 Phase I path with hexadecimal NAC, last ALGID indication and encrypted voice muting by key ID. Fields show the last received header and may be stale. No trunk following or decryption.
* **Voice Monitor** uses a 48 kHz discriminator and DSDcc. Select Auto 4800 for DMR, D-STAR, NXDN96 or Fusion, and 2400 for NXDN48. Turn on voice separately for Mac audio. Select a slot for DMR. Search the last 250 changes by substring. Symbol sync quality is a lock indicator, not a bit error rate. Existing Signal Decoder supplies DMR directory lookups and persistent history.
* **M17 Decoder** uses a dedicated VFO and audio stream. Select a sink in Brown and disable the module in Module Manager when unused.

Generated noise tests and module startup do not establish live voice quality. Privacy indications are protocol-specific.
