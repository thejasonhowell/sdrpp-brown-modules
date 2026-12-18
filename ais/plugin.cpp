#define Decoder ais_rx_Decoder
#define Receiver ais_rx_Receiver
#define MODULE_ID "ais_rx"
#define DESCRIPTION                                                            \
  "Tune Radio to 162.000 MHz for both AIS channels. Use at least 192 kS/s."
#define COMPLEX_INPUT
#define IQ_RATE 96000
#define IQ_BW 85000
#define MIN_RATE 192000
#define MAP_LAYER "Marine"
#define MAP_FREQ 162
#include "../shared/plot.hpp"
static unsigned fcs(const vector<int> &v) {
  unsigned c = 65535;
  for (int b : v) {
    unsigned t = (c ^ b) & 1;
    c = (c >> 1) ^ (t ? 0x8408 : 0);
  }
  return c;
}
struct Framer {
  int last = 0, reg = 0;
  vector<int> raw;
  bool active = false;
  vector<int> bit(int x) {
    int b = x == last;
    last = x;
    reg = ((reg << 1) | b) & 255;
    if (active)
      raw.push_back(b);
    if (raw.size() > 1200) {
      raw.clear();
      active = false;
    }
    if (reg != 126)
      return {};
    active = true;
    vector<int> v, bits;
    v.swap(raw);
    int ones = 0;
    for (int i = 0; i < int(v.size()) - 8; i++) {
      if (ones == 5) {
        if (v[i])
          return {};
        ones = 0;
        continue;
      }
      bits.push_back(v[i]);
      ones = v[i] ? ones + 1 : 0;
    }
    if (bits.size() < 56 || bits.size() % 8 || fcs(bits) != 0xf0b8)
      return {};
    bits.resize(bits.size() - 16);
    for (int i = 0; i < int(bits.size()); i += 8)
      reverse(bits.begin() + i, bits.begin() + i + 8);
    return bits;
  }
};
struct Channel {
  complex<float> history[41] = {}, last = {};
  int pos = 0, index = 0;
  float sum = 0, ring[10] = {}, taps[41];
  Framer phases[10];
  Channel() {
    float total = 0;
    for (int i = -20; i <= 20; i++) {
      float t = (i ? sin(M_PI * .21 * i) / (M_PI * i) : .21) *
                (.54 + .46 * cos(M_PI * i / 20));
      taps[i + 20] = t;
      total += t;
    }
    for (auto &a : taps)
      a /= total;
  }
  vector<int> feed(complex<float> z) {
    history[pos] = z;
    complex<float> y = 0;
    for (int j = 0; j < 41; j++)
      y += history[(pos + j + 1) % 41] * taps[j];
    pos = (pos + 1) % 41;
    auto q = y * conj(last);
    last = y;
    float v = atan2f(q.imag(), q.real());
    sum += v - ring[index];
    ring[index] = v;
    int i = index;
    index = (index + 1) % 10;
    return phases[i].bit(sum > 0);
  }
};
struct Decoder : Plot {
  Channel ch[2];
  complex<float> osc[96];
  int pos = 0;
  long long n = 0, seen[2] = {-100, -100};
  Decoder() {
    for (int i = 0; i < 96; i++)
      osc[i] = polar(1.f, float(2 * M_PI * 25 * i / 96));
  }
  void read(const vector<int> &v, int channel) {
    int type = bits(v, 0, 6);
    auto id = to_string(bits(v, 8, 30));
    if (id == "0")
      return;
    auto sign = [&](int i, int k) {
      int a = bits(v, i, k);
      return (a & (1 << (k - 1))) ? a - (1 << k) : a;
    };
    if (((type >= 1 && type <= 3) || type == 18 || type == 19) &&
        v.size() >= 168) {
      int p = type <= 3 ? 50 : 46;
      auto &t = targets[id];
      int s = bits(v, p, 10), course = bits(v, p + 66, 12);
      t.speed = s == 1023 ? -1 : s / 10.;
      t.course = course >= 3600 ? -1 : course / 10.;
      t.position(sign(p + 39, 27) / 600000., sign(p + 11, 28) / 600000.);
    } else if ((type == 5 && v.size() >= 232) ||
               (type == 24 && v.size() >= 160 && bits(v, 38, 2) == 0)) {
      string name;
      for (int j = 0; j < 20; j++) {
        int c = bits(v, (type == 5 ? 112 : 40) + 6 * j, 6);
        if (!c)
          break;
        name += char(c < 32 ? c + 64 : c);
      }
      targets[id].name = name;
      if (type == 5 && v.size() >= 422) {
        string dest;
        for (int j=0;j<20;j++) {
          int c=bits(v,302+6*j,6);
          if(!c) break;
          dest += char(c<32 ? c+64 : c);
        }
        targets[id].destination=dest;
      }
    } else
      return;
    report(id);
    status += "   AIS " + string(channel ? "B" : "A");
  }
  void feed(complex<float> z) {
    n++;
    auto x = osc[pos];
    pos = (pos + 1) % 96;
    for (int j = 0; j < 2; j++) {
      auto b = ch[j].feed(z * (j ? conj(x) : x));
      if (!b.empty() && n - seen[j] > 15) {
        seen[j] = n;
        read(b, j);
      }
    }
  }
};
#ifndef TEST
#include "../shared/module.hpp"
#endif
