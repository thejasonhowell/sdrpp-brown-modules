# WWV and WWVH
Build with `bash ../shared/build.sh wwv_rx`. Instance WWV, ID wwv_rx. Center Radio on 2.5, 5, 10 or 15 MHz with an HF-capable setup. The module uses the AM envelope directly. It tracks the 100 Hz digital pulses, validates marker cadence and BCD ranges and displays the last received UTC minute and ordinal day. Allow up to two minutes to acquire a complete frame. Years are interpreted as 2000–2099. The event log prefix is local reception time. No system clock changes or precision timing. This is not a WWVB receiver.

Reference [NIST WWV time code](https://www.nist.gov/pml/time-and-frequency-division/time-distribution/radio-station-wwv/wwv-and-wwvh-digital-time-code).
