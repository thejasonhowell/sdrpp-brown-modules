# SDR++ Brown Modules

**[Broadcast Survey and HD Radio v1.7](broadcast/README.md)** · [Apple Silicon download](https://github.com/thejasonhowell/sdrpp-brown-modules/releases/tag/v1.7) · Install after v1.6.6 for stitched sweeps, FM/HD scans, DX logs, AM Explorer and multiplex analysis.

**[Advanced decoders v1.6.6](advanced/README.md)** · [Source release](https://github.com/thejasonhowell/sdrpp-brown-modules/releases/tag/v1.6.6)

For the full Brown setup, install the v1.1 base, then Radio Map v1.5 and the v1.6.6 source build. The advanced pack adds Voice Monitor, M17, WSPR, Text Modes, ISM Sensors, UAT 978, HD Radio and RDS Plus. It updates DSD Legacy. Brown supplies FT8/FT4 and Radiosonde. Standard uses the v1.1 package only.

**[Radio Map v1.5 for Brown](https://github.com/thejasonhowell/sdrpp-brown-modules/releases/tag/v1.5)** · [Map setup](radio-map/README.md)

**[Download base modules v1.1 for Apple Silicon](https://github.com/thejasonhowell/sdrpp-brown-modules/releases/tag/v1.1)** · [Installation and rollback](release/INSTALL.md)

| Apple Silicon download | Required app build | Included |
| --- | --- | --- |
| [Brown v1.1](https://github.com/thejasonhowell/sdrpp-brown-modules/releases/download/v1.1/SDRpp-Brown-Modules-v1.1-macOS-arm64.zip) | 1.2.1-brown, Nov 23, 2026 | All 11 modules |
| [Standard v1.1](https://github.com/thejasonhowell/sdrpp-brown-modules/releases/download/v1.1/SDRpp-Standard-Modules-v1.1-macOS-arm64.zip) | 1.3.2, Nov 18, 2026 | Nine experimental ports. DSD Legacy and Spectrum Tools require Brown. |

Both packages require macOS 15 or later. Check the build date in the window title. For Brown built June 13, 2025 use [v1.0](https://github.com/thejasonhowell/sdrpp-brown-modules/releases/tag/v1.0). The v1.1 installer checks the host core, supports preview and saves a settings backup. [Rebuild from source](release/BUILD.md).

Independent, community-maintained modules for [SDR++ Brown](https://github.com/sannysanoff/SDRPlusPlusBrown). Install individual modules or use them together.

| Module | What it adds |
| --- | --- |
| [Signal Decoder](signal-decoder/) | CTCSS, DCS, DTMF, MDC1200, APRS positions, NOAA SAME headers and searchable DMR call history |
| [DSD Legacy](dsd-legacy/) | A repair for crashes in the legacy digital voice decoder used for D-STAR and NXDN. Keeps regular DSD available for DMR. |
| [Spectrum Tools](spectrum-tools/) | Automatic peak labels, bandwidth estimates, US band guide and local or UTC waterfall time marks |
| [CW Reader](cw/) | Morse text from an adjustable audio tone |
| [SSTV](sstv/) | Martin M1 color images with BMP export |
| [POCSAG](pocsag/) | 512, 1200 and 2400 baud numeric and alphanumeric paging |
| [AIS](ais/) | Dual-channel vessel positions, names and tracks |
| [ADS-B](adsb/) | 1090ES flight IDs, positions, velocity and altitude |
| [ACARS](acars/) | Single-channel VHF aircraft message blocks |
| [WEFAX](wefax/) | 60 and 120 LPM radiofax with phasing, horizontal alignment and BMP export |
| [WWV](wwv/) | WWV and WWVH 100 Hz time-code decoding |

## Compatibility

Developed against SDR++ Brown 1.2.1-brown for Apple Silicon, built November 23, 2026. Other builds may use different binary interfaces. The scripts expect the app at `/Applications/SDR++Brown.app`. This is an independent project.

From this repository's root, fetch the matching sources for both hosts once.

```sh
git clone https://github.com/sannysanoff/SDRPlusPlusBrown.git brown
git -C brown checkout c4535db9403c85e0088496f609ed04aa1fba6feb
git clone https://github.com/AlexandreRouma/SDRPlusPlus.git standard
git -C standard checkout bad387c032d7299b6927a0c462cf98eaedaba835
```

Follow the module links above for builds, tests and installation. Quit Brown and back up its configuration before editing it. Modules load from Application Support, leaving the signed application intact.

## Installing additional modules

Build inside each module directory. Copy its dylib into `~/Library/Application Support/sdrpp-brown/`. With Brown closed and your settings backed up, append the absolute path to the modules array in config.json and add an entry to moduleInstances using the name and module ID from its README. For example, the entry for Spectrum Tools is `"Spectrum Tools":{"enabled":true,"module":"spectrum_tools"}`. Preserve other entries. Remove those entries to uninstall. The shared build script targets the macOS app and requires the same headers as Signal Decoder.

New decoders are opt-in per session. Start the main Radio receiver, expand one module and use Start. Stop before changing sources, switching modes or retuning. Reset clears that module's state. CW and image modes use Radio audio, preferably 48 kHz. Data decoders take their own channel from Brown's IQ stream. Each new directory includes a standalone generated-signal or frame test. Run `clang++ -std=c++17 -O2 test.cpp -o test && ./test` from it.

The AIS and ADS-B plots use a configurable local center and show recent position trails. One RTL-SDR cannot cover both bands at once. The new modules were tested with generated signals or example frames. Reception and decoding quality still need field testing.

## Scope and privacy

Signal Decoder uses an offline lookup database. DMR history is saved locally by default and can be disabled or erased in the panel. The source includes Peoria, Illinois examples for the APRS map, county filter and repeater labels. These geographic defaults are currently in the source. No personal settings, received traffic, lookup databases or app binaries are distributed here.

SAME decoding is experimental. Use official warning services for safety decisions. DSD Legacy has passed generated-signal testing and an initial user-reported D-STAR listening test. NXDN reception remains unverified.

## License

See [COPYING](COPYING) for the GPLv3 license. The DSD Legacy build downloads upstream sources that retain their own licenses and attribution.

