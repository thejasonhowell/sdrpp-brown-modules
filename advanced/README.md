# Advanced decoders for Brown 1.2.1, November 23, 2026

Source builds for Apple Silicon. Use the pinned Brown Git checkout and build DSD Legacy as described in the main README and release/BUILD.md. Install Homebrew codec2. Run `bash advanced/prepare.sh` from the repository root. The scripts use [DSDcc](https://github.com/f4exb/dsdcc) with mbelib and Brown's M17 source with libcorrect and Codec2. Keep these dependencies installed. See the upstream projects for licenses.

* **Radio → DSD Legacy** uses the existing conventional P25 Phase I path with hexadecimal NAC, last ALGID indication and encrypted voice muting by key ID. Fields show the last received header and may be stale. No trunk following or decryption.
* **Voice Monitor** uses a 48 kHz discriminator and DSDcc. Select Auto 4800 for DMR, D-STAR, NXDN96 or Fusion, and 2400 for NXDN48. Turn on voice separately for Mac audio. Select a slot for DMR. Search the last 250 changes by substring. Symbol sync quality is a lock indicator, not a bit error rate. Existing Signal Decoder supplies DMR directory lookups and persistent history.
* **M17 Decoder** uses a dedicated VFO and audio stream. Select a sink in Brown and disable the module in Module Manager when unused.

Generated noise tests and module startup do not establish live voice quality. Privacy indications are protocol-specific.

## Install v1.6.6

This is a source release. The helper programs use local dependencies. Start from a clean checkout with Apple command line tools, CMake, pkg-config, Python 3, FFTW, VOLK, GLFW, fmt, Homebrew codec2, librtlsdr, libusb and OpenSSL. Use the full upstream Brown checkout from the root README, including the M17 and libcorrect directories. WSJT-X in /Applications/wsjtx.app supplies wsprd. Install [Radio Map](../radio-map/README.md) first for the map and feeds. Standard SDR++ is unsupported by these additions.

Run from the project root after fetching Brown. The first two commands download and compile dependencies. Skip the first command if the current DSD Legacy build is already complete.

```sh
(cd dsd-legacy && bash prepare.sh)
bash advanced/prepare.sh
python3 advanced/install.py --dry-run
python3 advanced/install.py
```

Quit Brown before installing. Save the printed backup. To restore, quit Brown and run `python3 advanced/install.py --restore "/full/path/to/printed-backup.json"`. The installer leaves earlier modules on disk. The advanced pack provides nine libraries including a replacement DSD Legacy. The complete base, map and advanced installation contains 20 active custom module paths.

## Reception guide

| Panel | How to test |
| --- | --- |
| FT8/FT4 Decoder | Use Brown's built-in panel. For the map set the local ALL.TXT path as described in the map guide. Logging is optional. |
| WSPR | USB, 14.0956 MHz or another WSPR dial frequency. Enter the dial MHz, select 48 kHz Radio audio and start before an even UTC minute. Wait for 114 seconds of audio and WSJT-X decoding. Grid spots feed Radio Map. |
| Text Modes | USB. Start with 2125 Hz mark, 170 Hz shift and 45.45 baud for RTTY. For BPSK31 or BPSK63 center the carrier on 1500 Hz. Adjust bit timing if needed. Manual tuning and stable audio are essential. |
| Radiosonde | Brown's included decoder supplies the most recent position to Radio Map. Select the correct sonde type. |
| ISM Sensors | Tune 433.920 MHz. Four-second batches of IQ are decoded offline with rtl_433. |
| UAT 978 | 978 MHz, at least 2.4 MS/s. Four-second IQ batches use dump978 and uat2text for UAT and FIS-B text. No navigation or safety use. |
| HD Radio | Center on the FM station. Use 2.4 MS/s or more. Start the decoder and wait for Digital sync. Green buttons indicate programs with recent decoded audio. Click HD1 through HD8 to play only that digital program through Mac output. Uncheck HD only or stop the decoder to restore Radio. A gray channel may be silent. There is no analog fallback. ID3 depends on broadcaster support. |
| RDS Plus | Center on the FM station, start and wait for valid groups. Displays PI, station text, AF list and RT+ title/artist when transmitted. Reset when changing stations. |

Stop and reset before retuning. The batch modules use temporary local files and subprocesses, and may miss packets at boundaries. Leave the panel open to view results. One tuner cannot monitor unrelated bands at once. Do not use experimental decodes for aviation, navigation or emergency decisions.

### Implementation and verification

- [DSDcc](https://github.com/f4exb/dsdcc), [fldigi Varicode](https://github.com/w1hkj/fldigi), [rtl_433](https://github.com/merbanan/rtl_433), [dump978](https://github.com/mutability/dump978) and [nrsc5](https://github.com/theori-io/nrsc5) revisions are pinned in prepare.sh. Third-party projects retain their licenses. The helper programs are built locally.
- Synthetic tests cover RTTY, BPSK31, BPSK63, RDS, AF and RT+ tags. The voice stress checks use generated samples. The HD test uses silence and an injected metadata event. Upstream UAT samples exercise the text parser separately from reception.
- Both app startup and decoder loading were checked using temporary Brown profiles. Live reception, long-running capture, satellite data, audio quality, and isolated fresh-machine installation still require field testing.
