#define Decoder acars_rx_Decoder
#define Receiver acars_rx_Receiver
#define MODULE_ID "acars_rx"
#define DESCRIPTION                                                            \
  "VHF ACARS • Center Radio on one AM channel. Local checksum-verified "       \
  "blocks."
#define AMPLITUDE
#define IQ_RATE 24000
#define IQ_BW 14000
#define MIN_RATE 24000
#include "../shared/common.hpp"
inline unsigned crc16(unsigned c, int byte) {
  c ^= byte;
  for (int i = 0; i < 8; i++)
    c = (c >> 1) ^ ((c & 1) ? 0x8408 : 0);
  return c;
}
struct Block {
  unsigned shift = 0, crc = 0;
  int k = -1, tail = 0;
  bool inv = false;
  string msg;
  string bit(int b) {
    shift = ((shift >> 1) | (b << 23)) & 0xffffff;
    if (k < 0) {
      if (shift == 0x011616 || shift == 0xfee9e9) {
        inv = shift != 0x011616;
        msg.clear();
        crc = tail = k = 0;
      }
      return {};
    }
    if (++k < 8)
      return {};
    k = 0;
    int v = (shift >> 16) ^ (inv ? 255 : 0);
    crc = crc16(crc, v);
    if (tail) {
      if (--tail)
        return {};
      k = -1;
      if (crc || msg.size() < 12)
        return {};
      return msg.substr(1, 7) + "  Label " + msg.substr(9, 2) + "  " +
             (msg.size() > 13 ? msg.substr(13) : "");
    }
    if (!__builtin_parity(v) || msg.size() > 250) {
      k = -1;
      return {};
    }
    if (v == 0x83 || v == 0x97) {
      tail = 2;
      return {};
    }
    v &= 127;
    msg += char(v >= 32 && v < 127 ? v : 32);
    return {};
  }
};
struct Decoder : Output {
  Block parsers[10][8];
  complex<float> taps[20], phase[8];
  float hist[20] = {}, dc = 0;
  unsigned n = 0, last = 0;
  Decoder() {
    for (int i = 0; i < 20; i++)
      taps[i] = polar(float(sin(M_PI * (i + .5) / 20)),
                      float(2 * M_PI * 1800 * i / 24000));
    for (int j = 0; j < 8; j++)
      phase[j] = polar(1.f, float(M_PI * j / 8));
  }
  void feed(float v) {
    dc += .008 * (v - dc);
    hist[n % 20] = v - dc;
    complex<float> y = 0;
    for (int i = 0; i < 20; i++)
      y += hist[(n + 20 - i) % 20] * taps[i];
    // At 2400 baud the center advances 270 degrees per bit. Test carrier
    // phases.
    for (int j = 0; j < 8; j++) {
      auto a = y * phase[j];
      auto msg = parsers[n % 10][j].bit(a.real() > 0);
      if (!msg.empty() && n - last > 80) {
        last = n;
        status = "Valid ACARS block";
        event(msg);
      }
    }
    n++;
  }
  void ui() {}
};
#ifndef TEST
#include "../shared/module.hpp"
#endif
