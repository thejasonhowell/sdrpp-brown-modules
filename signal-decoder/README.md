# Signal Decoder for SDR++ Brown

Built for the Apple Silicon SDR++ Brown 1.2.1-brown app dated November 23, 2026. The plugin runs locally and does not transmit or upload decoded traffic. DMR metadata is saved locally by default. Radio IDs, packets and timestamps are visible to people looking at the screen. Clear resets the live map and recent display only. The rolling log holds up to 25 events. Retuning retains the log and map until you clear them.

## Version 1.1
Open DMR history to search by callsign, talkgroup, ID, frequency, site or local date. The newest 100 matches are displayed. The save switch persists, and Erase history requires two clicks. The last 10,000 DMR events are kept in dmr-history.sqlite in Brown’s settings folder. This repository excludes personal logs. Labels are offline snapshots from RadioID and BrandMeister with local PALS overrides. An ID lookup is not authentication. Use directory.py with https://radioid.net/static/user.csv saved as users.csv and https://api.brandmeister.network/v2/talkgroup as groups.json in a fresh directory to regenerate dmr-directory.sqlite. Place it beside the plugin while Brown is closed.

A duration is measured from received samples between matching header and terminator within ten minutes on the same tuning. A missing header gives no duration. Short duplicate frames are suppressed. Lost or missing frames can skew results. CC requires valid slot type parity. TS requires a valid repeater downlink CACH. Subscriber input bursts can show TS ?. W9NJM, WX9PIA and KT9Y labels reflect frequency within 3 kHz of their published input/output pairs. A nearby frequency does not prove the signal source.

## Receiving

Start the receiver, tune the main Radio channel, expand Signal Decoder at the top of the sidebar, and click Start decoding. One frequency is monitored at a time. Keep Brown drawing its spectrum so the decoder can follow retuning. Use Stop decoding before changing hardware or unloading the plugin. Starting the receiver and starting the decoder are separate controls.

* For CTCSS, DCS, DTMF and MDC1200, use an active conventional narrow FM voice channel. DCS normal and inverted labels are equivalent representations. The displayed MDC unit number and operation are hexadecimal. DTMF is displayed as a rolling sequence. Short or noisy tones may be missed or misidentified.
* For APRS, choose 144.390 MHz FM in North America or your local APRS frequency. Open APRS map and adjust the radius. The north-up plot uses approximate town reference points and shows the latest position per station in green. Hover a point for coordinates. The list includes stations outside the plot. Supports 1200 baud AX.25 UI frames with valid FCS and standard uncompressed or base-91 compressed station positions. Mic-E, objects, ambiguous positions, and 9600 baud are outside this version.
* For weather, tune to your local NOAA transmitter in FM (162.475 MHz for WXJ71 in Peoria) and open NOAA SAME. Two identical well-formed headers are required. The county checkbox limits the event display to Peoria, Tazewell and Woodford counties, including statewide and national messages. The history hides all raw weather headers while filtered. The display is a last-received message, not a current warning or an alarm. It cannot monitor weather while tuned elsewhere. Keep an official warning source available.
* For DMR, tune a local repeater. Use Brown's DSD mode for audio. This plugin independently reads clean group and individual full link-control voice headers or terminators. The last ID can remain after a call ends. It does not track trunking, decode embedded late entry data, separate slots, correct damaged frames or decrypt voice.
* Inactive values can persist when the receiver stops. Clear before comparing channels. This is an experimental build tested with generated samples, not calibrated over the air.

## Files and recovery

Brown stores settings under `~/Library/Application Support/sdrpp-brown`. Disable Signal Decoder in Module Manager before upgrading. To uninstall, quit Brown, remove its instance and module path from config.json, and move signal_decoder.dylib out of the folder. Retain dmr-history.sqlite if you want to keep your log.

## Developer notes

Use the Brown headers at https://github.com/sannysanoff/SDRPlusPlusBrown/tree/c4535db9403c85e0088496f609ed04aa1fba6feb in ../brown. Requires Apple clang, Homebrew headers including VOLK, FFTW, GLFW and fmt, and the existing Brown Frameworks directory. Run bash build.sh. Compile the synthetic protocol tests with clang++ -std=c++17 -O2 test.cpp -o test and run ./test. Run bash host.sh to exercise a generated 100 Hz FM IQ stream, GUI rendering and repeated plugin start/stop against the installed core. The standalone harness exits after explicit plugin and IQ teardown to avoid Brown's background audio and global GUI finalizers outside the normal app lifecycle. It does not test graceful application exit.

Protocol references include the AX.25 and APRS specifications, the DMR full LC layout used by MMDVMHost, SDRangel DCS parity definitions and Matthew Kaufman's MDC protocol documentation/source. No third-party MDC library is linked. Plugin source supplied under GPLv3, see [COPYING](../COPYING).

## Reproducing the tests

Run the protocol tests as above. For the directory and history tests run the following in this source directory. The directory fixture is synthetic and separate from your live files.

```sh
mkdir -p testdir
sqlite3 testdir/dmr-directory.sqlite "CREATE TABLE IF NOT EXISTS radios(id INTEGER PRIMARY KEY,name TEXT); CREATE TABLE IF NOT EXISTS groupset(id INTEGER PRIMARY KEY,name TEXT); INSERT OR REPLACE INTO radios VALUES(1234567,'TEST01'); INSERT OR REPLACE INTO groupset VALUES(311752,'CI-Local');"
clang++ -std=c++17 -O2 verify.cpp -lsqlite3 -o verify && ./verify
```

For a new install, quit Brown and back up its settings. Copy the built dylib and generated lookup database to Brown's configuration directory. Append the absolute dylib path to the modules array in config.json. Add an enabled instance named Signal Decoder with module name signal_decoder to moduleInstances. Preserve existing entries. Launch Brown and verify that Signal Decoder appears in the sidebar.

The [DSD Legacy repair](../dsd-legacy/) is a separate optional module for Brown. Install it separately for legacy digital voice.
