# SDR++ Modules v1.1

## Before you install

Choose the matching ZIP for Apple Silicon and macOS 15 or later. Use native arm64 Python 3.9 or later. The installer checks the core library in /Applications before installation.

| Package | Required build | Profile | Version folder |
| --- | --- | --- | --- |
| Brown, 11 modules | SDR++Brown.app 1.2.1-brown, Nov 23, 2026 | sdrpp-brown | Brown-Modules-v1.1 |
| Standard, 9 experimental modules | SDR++.app 1.3.2, Nov 18, 2026 | sdrpp | Standard-Modules-v1.1 |

Spectrum Tools and DSD Legacy are Brown-only. Standard lacks the required waterfall and radio interfaces. Launch and generated-signal testing do not establish live reception. Testing used macOS 26.2. Other Brown builds can have incompatible binary interfaces. Keep each package with its matching app. For Brown built June 13, 2025 use v1.0. If upgrading from v1.0, quit Brown before replacing the app, then run a full v1.1 install before reopening. Keep the original app with its matching backup. The modules are locally ad-hoc signed and have no Apple notarization. If macOS blocks them, use a local build from the matching source. Keep system security settings enabled.

For a new profile, start the selected app once to create its settings, then quit all SDR++ instances. The included installer requires native arm64 Python 3.9 or later. It needs no administrator rights. It leaves the app bundle and frequency bookmarks alone.

## Install

1. Download your macOS ZIP and SHA256SUMS.txt from the [v1.1 release](https://github.com/thejasonhowell/sdrpp-brown-modules/releases/tag/v1.1). Run the following in Terminal from your download folder and compare the printed value with the matching line in SHA256SUMS.txt.

   ```sh
   shasum -a 256 SDRpp-*-Modules-v1.1-macOS-arm64.zip
   ```

2. Extract the ZIP. Open Terminal in the extracted folder containing install.py. Preview the changes, then install.

   ```sh
   python3 install.py --dry-run
   python3 install.py
   ```

   To install only selected modules, replace the second command with a selection such as `python3 install.py --only ais_rx cw_reader`. See `python3 install.py --help` for all IDs. On Brown, installing DSD Legacy switches the existing VHF Digital Modes instance to the repaired provider. Regular DSD remains available. The installer preserves existing disabled states and stops if it finds conflicting instances.

3. Save the backup path printed by the installer. Reopen your app. Expand the desired panel and choose Start after tuning Radio. Stop the decoder before changing receiver sources. On Brown, for D-STAR, choose **Radio → DSD Legacy**. Spectrum Tools draws automatically when enabled.

## Quick reception guide

| Panel | Starting point |
| --- | --- |
| Spectrum Tools | Enable peaks, US band guide or waterfall times. Timestamps are estimated from stream time and FFT rate. |
| Signal Decoder | Center Radio on a conventional FM or DMR signal. APRS uses 1200 baud AX.25. Map, county and repeater defaults are for central Illinois. |
| DSD Legacy | Repaired legacy sample reader. An earlier build passed an initial D-STAR listening test. NXDN remains unverified. |
| CW Reader | CW or USB audio. Match the pitch setting to the received tone. |
| SSTV | Martin M1 only. Start before line sync. Save BMP exports received rows. |
| POCSAG | Authorized 512, 1200 or 2400 baud signals. |
| AIS | Center Radio on 162.000 MHz. Keep both channels in the passband. |
| ADS-B | Center on 1090 MHz with 2.4 MS/s and no decimation. DF17 airborne reports only. |
| ACARS | One conventional VHF AM channel. |
| WEFAX | USB, 1500 Hz black and 2300 Hz white. Select 60 or 120 LPM. |
| WWV | AM time code at 100 Hz. Allow two minutes. No system clock changes. |

An appropriate receiver and antenna are needed for each band. The decoders are experimental. Do not rely on them for navigation or emergency alerts. For details, see the [module documentation](https://github.com/thejasonhowell/sdrpp-brown-modules/tree/v1.1).

## Data and rollback

Modules are stored under `~/Library/Application Support/<profile>/<version folder>/` using the table above. Signal Decoder saves DMR metadata locally by default. Use DMR history to disable logging or erase it. No lookup database is bundled. A directory warning is expected without one and numeric IDs still work. To use a compatible existing dmr-directory.sqlite, copy it alongside signal_decoder.dylib while the app is closed. See the Signal Decoder source folder to build one. An earlier log in another folder remains there.

To roll back, quit Brown and run the following from the extracted folder, substituting the actual full backup path printed at installation.

```sh
python3 install.py --restore "/full/path/to/config-before-Brown-Modules-v1.1-TIMESTAMP.json"
```

For Standard use the printed Standard-Modules backup path. This restores the entire prior config.json, including settings changed since installation. The installer first saves the current configuration. It does not delete modules or history. If you installed in stages, restore the original backup to undo all stages. Move the version folder out of Application Support only after the restored configuration no longer references it.

## Manual installation

With the app closed, back up config.json. Copy the desired dylibs from modules into the version folder above. Append each absolute file path to the modules array. For each library add an enabled instance in moduleInstances whose module value is the filename without .dylib. Use the names in install.py. On Brown, for dsd_legacy edit the existing VHF Digital Modes entry instead of creating a second instance. Never load two versions of the same module. To undo, restore the backup while the app is closed.
