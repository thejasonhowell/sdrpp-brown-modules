#define Decoder adsb_rx_Decoder
#define Receiver adsb_rx_Receiver
#define MODULE_ID "adsb_rx"
#define DESCRIPTION                                                            \
  "1090ES • Center Radio on 1090 MHz. Use 2.4 MS/s or higher with no "       \
  "decimation."
#define POWER
#define IQ_RATE 2000000
#define IQ_BW 2000000
#define MIN_RATE 2000000
#define MAP_LAYER "Aircraft"
#define MAP_FREQ 1090
#include "../shared/plot.hpp"
struct Pair {
  double lat[2] = {}, lon[2] = {};
  long long stamp[2] = {-30000000, -30000000};
  static int mod(int a, int b) { return (a % b + b) % b; }
  static int nl(double a) {
    if (abs(a) >= 87)
      return abs(a) == 87 ? 2 : 1;
    double c = cos(a * M_PI / 180);
    return int(floor(2 * M_PI /
                     acos(clamp(1 - (1 - cos(M_PI / 30)) / (c * c), -1., 1.))));
  }
  void update(Target &t, int odd, double y, double x, long long n) {
    lat[odd] = y;
    lon[odd] = x;
    stamp[odd] = n;
    if (abs(stamp[0] - stamp[1]) > 20000000)
      return;
    int j = int(floor(59 * lat[0] - 60 * lat[1] + .5));
    double l[2];
    for (int i = 0; i < 2; i++) {
      l[i] = 360. / (60 - i) * (mod(j, 60 - i) + lat[i]);
      if (l[i] >= 270)
        l[i] -= 360;
      if (abs(l[i]) > 90)
        return;
    }
    int zones = nl(l[0]);
    if (zones != nl(l[1]))
      return;
    int z = max(1, zones - odd);
    int m = int(floor(lon[0] * (zones - 1) - lon[1] * zones + .5));
    double lng = 360. / z * (mod(m, z) + lon[odd]);
    if (lng >= 180)
      lng -= 360;
    t.position(l[odd], lng);
  }
};
struct Decoder : Plot {
  float ring[512] = {};
  unsigned idx = 0;
  long long n = 0;
  map<string, Pair> pairs;
  void read(const vector<int> &b) {
    if (bits(b, 0, 5) != 17)
      return;
    unsigned c = 0;
    for (int v : b) {
      bool top = c & 0x800000;
      c = ((c << 1) | v) & 0xffffff;
      if (top)
        c ^= 0xfff409;
    }
    if (c)
      return;
    char addr[16];
    snprintf(addr, 16, "%06X", bits(b, 8, 24));
    int type = bits(b, 32, 5);
    auto &t = targets[addr];
    if (type >= 1 && type <= 4) {
      string s;
      for (int j = 0; j < 8; j++) {
        int v = bits(b, 40 + 6 * j, 6);
        if (v >= 1 && v <= 26)
          s += char(64 + v);
        else if (v >= 48 && v <= 57)
          s += char(v);
      }
      t.name = s;
    } else if (type >= 9 && type <= 18) {
      int alt = bits(b, 40, 12);
      if (alt & 16)
        t.alt = (((alt & 0xfe0) >> 1) | (alt & 15)) * 25 - 1000;
      if (pairs.size() > 512)
        pairs.clear();
      pairs[addr].update(t, b[53], bits(b, 54, 17) / 131072.,
                         bits(b, 71, 17) / 131072., n);
    } else if (type == 19 && (bits(b, 37, 3) == 1 || bits(b, 37, 3) == 2)) {
      int scale = bits(b, 37, 3) == 1 ? 1 : 4;
      int x = bits(b, 46, 10) - 1, y = bits(b, 57, 10) - 1;
      if (x >= 0 && y >= 0) {
        x *= b[45] ? -1 : 1;
        y *= b[56] ? -1 : 1;
        t.speed = hypot(x, y) * scale;
        t.course = fmod(atan2(x, y) * 180 / M_PI + 360, 360);
      }
    }
    report(addr);
  }
  void feed(float power) {
    ring[idx] = ring[idx + 256] = power;
    idx = (idx + 1) & 255;
    if (++n < 240)
      return;
    float *x = ring + ((idx + 16) & 255);
    if (x[0] <= x[1] || x[2] <= x[3] || x[7] <= x[6] || x[9] <= x[10])
      return;
    float peak = (x[0] + x[2] + x[7] + x[9]) * .25f;
    if (peak < 1e-13 || min({x[0], x[2], x[7], x[9]}) < peak * .32)
      return;
    for (int i : {1, 3, 4, 5, 6, 8, 10, 11, 12, 13, 14, 15})
      if (x[i] > peak * .55)
        return;
    vector<int> b(112);
    for (int i = 0; i < 112; i++)
      b[i] = x[16 + 2 * i] > x[17 + 2 * i];
    read(b);
  }
};
#ifndef TEST
#include "../shared/module.hpp"
#endif
