# Broadcast Survey and HD Radio 1.7

For SDR++ Brown 1.2.1-brown built November 23, 2026 on Apple Silicon. This package adds **Broadcast Survey** and replaces **HD Radio**. Install it last if you use the earlier advanced pack.

## Install

Use the macOS 26 arm64 ZIP with Homebrew FFTW and librtlsdr under /opt/homebrew. The modules are ad hoc signed. Verify the published SHA-256 before use. Quit all SDR++ instances, open Terminal in the extracted folder and run the following commands.

```sh
python3 broadcast/install.py --dry-run
python3 broadcast/install.py
```

The installer checks Brown's core, creates a config backup and updates the Brown profile. To roll back, quit Brown and run `python3 broadcast/install.py --restore "/path/to/printed/backup.json"`. This restores settings from the time of installation.

## Scan and compare

Start the receiver with the Radio VFO and FFT visible. Stop other scanners and recordings. Scans use the same tuner and interrupt listening. Keep gain fixed across runs. Use WFM for analog FM listening.

* **Spectrum stitching** sweeps overlapping slices and blends their inner 84% into a 4,096-point trace. Set From and To in MHz, then click Sweep. Only use frequencies your source can tune. The display shows relative FFT levels. Short signals between visits can be missed.
* **Scan FM** checks 88.1 through 107.9 MHz in 200 kHz steps, about 65 seconds plus tuning overhead. Margin compares channel power levels with a lower percentile of the displayed FFT. Adjust the threshold or show weak channels. Peaks can include interference.
* **Scan FM + HD** requires starting HD Radio first. Try 2.4 MS/s with a 10-second dwell, about 17 minutes per band. Longer dwell helps slow IDs and subchannels. Click an HD button in the log to retune and wait for fresh audio. Stop and return restores tuning. Manual tuning cancels the scan.
* **DX log** shows received IDs and PI separately from bookmark references. Matching frequencies show level changes from the previous scan. Results include the configured Maidenhead grid and local time. Update the grid when changing locations. Survey files may disclose location.
* **AM Explorer** covers 530–1700 kHz in 10 kHz steps. Select AM with an HF-capable source. The approximate solar elevation uses the first four grid characters. Candidates use your bookmarks plus four [Chicago signals listed for Peoria](https://worldradiomap.com/us-il/peoria). The guide cannot identify AM stations by carrier alone.

Brown saves spectrum CSVs and survey JSON in `~/Library/Application Support/sdrpp-brown/`. Partial scans with results also update broadcast-last.json. Export bookmarks writes a separate JSON file. Create a new list in Frequency Manager before importing to avoid merging into an existing list.

## HD Radio

* **HD Explorer** lists program types and metadata when transmitted. Green indicates recent decoded audio. MER measures digital modulation quality. Artwork requires a matching broadcast image and program reference.
* **FM multiplex** displays 0–114 kHz, including stereo pilot, difference audio, RDS and possible SCA subcarriers. The labels identify frequency regions. Energy alone cannot confirm a service.
* **Analog vs HD1** switches between Radio audio and digital output. Wait about 20 seconds on matching program material before estimating delay. This compares audio power at 20 ms intervals and includes decoder timing uncertainty. It cannot measure speaker latency or certify transmitter alignment.

## Source and checks

Use the pinned Brown headers and dependencies in advanced/README.md. After building nrsc5 and FAAD2-HDC with advanced/prepare.sh, run `bash broadcast/buildhd.sh` and `bash broadcast/build.sh` from the repository root. These run the HD decoder test and synthetic overlap, pilot and delay checks. The source ZIP includes the corresponding nrsc5 and FAAD2-HDC sources and their licenses. The host application and Homebrew libraries are separate.
