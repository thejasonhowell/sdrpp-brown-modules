# SDR++ Brown Modules

Two independent, community-maintained modules for [SDR++ Brown](https://github.com/sannysanoff/SDRPlusPlusBrown). Install either one or use them together.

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
