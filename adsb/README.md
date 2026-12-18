# ADS-B
Run `bash ../shared/build.sh adsb_rx`. Instance ADS-B, ID adsb_rx. Center the receiver and Radio at **1090 MHz**. Use 2.4 MS/s and no decimation. A narrow VFO filter for audio does not narrow the independent decoder.

This first implementation checks DF17 CRC, reads flight identifiers, Q-bit barometric altitude and ground velocity, and pairs even/odd airborne CPR messages up to ten seconds apart. The local plot needs both messages. Surface, 978 UAT and error repair are outside this version. For hobby monitoring only. The tests use published example frames from [The 1090MHz Riddle](https://mode-s.org/1090mhz/).
