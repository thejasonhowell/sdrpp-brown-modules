# SDR++ Brown Modules

Independent, community-maintained modules for [SDR++ Brown](https://github.com/sannysanoff/SDRPlusPlusBrown). Install individual modules or use them together.

| Module | What it adds |
| --- | --- |
| [Signal Decoder](signal-decoder/) | CTCSS, DCS, DTMF, MDC1200, APRS positions, NOAA SAME headers and searchable DMR call history |
| [DSD Legacy](dsd-legacy/) | A repair for crashes in the legacy digital voice decoder used for D-STAR and NXDN. Keeps regular DSD available for DMR. |

## Compatibility

Developed against SDR++ Brown 1.2.1-brown for Apple Silicon, built June 13, 2025. Other builds may use different binary interfaces. The scripts expect the app at `/Applications/SDR++Brown.app`. This is an independent project.

From this repository's root, fetch the matching Brown sources once.

```sh
git clone https://github.com/sannysanoff/SDRPlusPlusBrown.git brown
git -C brown checkout ec20cc23be2285d2f61c48482bd683652d5e73f4
```

Follow the module links above for builds, tests and installation. Quit Brown and back up its configuration before editing it. Both modules load from Application Support, leaving the signed application intact.

## Scope and privacy

Signal Decoder uses an offline lookup database. DMR history is saved locally by default and can be disabled or erased in the panel. The source includes Peoria, Illinois examples for the APRS map, county filter and repeater labels. These geographic defaults are currently in the source. No personal settings, received traffic, lookup databases or app binaries are distributed here.

SAME decoding is experimental. Use official warning services for safety decisions. DSD Legacy has passed generated-signal testing and an initial user-reported D-STAR listening test. NXDN reception remains unverified.

## License

See [COPYING](COPYING) for the GPLv3 license. The DSD Legacy build downloads upstream sources that retain their own licenses and attribution.

## Additional modules

* [Spectrum Tools](spectrum-tools/) adds live peak labels, estimated widths, scrolling local or UTC time and a US band guide.

### Installing additional modules

Build inside each module directory. Copy its dylib into `~/Library/Application Support/sdrpp-brown/`. With Brown closed and your settings backed up, append the absolute path to the modules array in config.json and add an entry to moduleInstances using the name and module ID from its README. For example, the entry for Spectrum Tools is `"Spectrum Tools":{"enabled":true,"module":"spectrum_tools"}`. Preserve other entries. Remove those entries to uninstall. The shared build script targets the macOS app and requires the same headers as Signal Decoder.

* [CW Reader](cw/) decodes Morse letters and digits from a selected audio tone.
* [SSTV](sstv/) receives Martin M1 color pictures and saves BMP files.
* [POCSAG](pocsag/) displays validated numeric and text pages from authorized signals.

New decoders are opt-in per session. Start the main Radio receiver, expand one module and use Start. Stop before changing sources, switching modes or retuning. Reset clears that module's state. CW and image modes use Radio audio, preferably 48 kHz. Data decoders take their own channel from Brown's IQ stream. Each new directory includes a standalone generated-signal or frame test. Run `clang++ -std=c++17 -O2 test.cpp -o test && ./test` from it.
* [AIS](ais/) monitors both marine AIS channels.
* [ADS-B](adsb/) receives 1090ES aircraft reports.

Both plot recent positions and trails relative to a configurable center. Each uses an independent VFO within the current SDR bandwidth. A single ordinary RTL-SDR cannot cover marine and aviation frequencies simultaneously.

* [ACARS](acars/) decodes conventional VHF AM aircraft message blocks.
* [WEFAX](wefax/) receives black-and-white HF radiofax images.
* [WWV](wwv/) reads UTC date and time from 100 Hz AM broadcast time codes.
