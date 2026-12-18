# Radio Map 1.5 for SDR++ Brown

Requires Apple Silicon, macOS 15+, native Python 3.9+ and the Nov 23, 2026 Brown build in Applications. This incremental pack replaces the Signal Decoder, AIS and ADS-B feed modules and adds Radio Map. Start with the v1.1 Brown pack for the other seven modules. Quit SDR++ before installing. In the extracted package root run

```sh
python3 radio-map/install.py --dry-run
python3 radio-map/install.py
```

Keep the first printed backup path. To undo, quit Brown and run `python3 radio-map/install.py --restore "/path/to/first-backup.json"`. The installer copies any existing Signal Decoder databases into its version folder on first install. Later history stays there. No reception data is bundled.

Open **Radio Map → Open Radio Map**. Set **My Grid** in Source. Start the appropriate decoder and use its normal tuning. Select a marker to see distance and true bearing. Tune changes frequency only. A single receiver cannot monitor widely separated bands simultaneously.

* Live ADS-B, AIS and APRS positions come from active decoders. AIS destinations require message 5. APRS text attaches to a known position. Aircraft course is ground track.
* Brown's Radiosonde panel supplies its last fix. For FT8/FT4, enable ALL.TXT in the built-in decoder and set the absolute path to ALL.TXT inside the Brown profile. Grid paths use approximate grid centers. The reader starts with up to 64 KiB of recent log data. Track time represents observation by the map.
* Edit radio-map.json in ~/Library/Application Support/sdrpp-brown and click Reload stations. Each row contains layer, label, description, latitude, longitude and MHz. The Peoria examples are approximate area centers. Add local FM, DMR, Fusion, D-STAR or NXDN sites as Repeaters. Use Weather for NOAA sites.
* Online street tiles, US NEXRAD and CelesTrak elements are optional. Tile providers see the requested area. The WebKit cache is best effort only. Without internet, local contacts still plot on a blank background. Satellite positions are SGP4 estimates and require an orbit download. Reopen Brown to clear tracks. Use official sources for warnings and navigation.

Build with `npm install --prefix radio-map --ignore-scripts` and `bash radio-map/build.sh` after setting up the pinned Brown headers per the project README. Leaflet and satellite.js are embedded locally under their included licenses. Tested with synthetic positions and isolated app startup. Live feeds, remote services and RF reception require independent verification.
