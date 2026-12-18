#define TEST
#include "plugin.cpp"
#include <cassert>
int main() {
  for (int dir : {-1, 1}) {
    Decoder d;
    vector<int> b(168);
    auto put = [&](int p, int k, int a) {
      for (int i = 0; i < k; i++)
        b[p + i] = a >> (k - 1 - i) & 1;
    };
    put(0, 6, 1);
    put(8, 30, 123456789);
    put(61, 28, -54000000);
    put(89, 27, 24000000);
    for (int i = 0; i < 168; i += 8)
      reverse(b.begin() + i, b.begin() + i + 8);
    int c = fcs(b) ^ 65535;
    for (int i = 0; i < 16; i++)
      b.push_back(c >> i & 1);
    double phase = 0;
    int state = 1;
    auto bit = [&](int v) {
      if (!v)
        state = -state;
      for (int j = 0; j < 10; j++) {
        phase += 2 * M_PI * (dir * 25000 + state * 2400) / 96000;
        d.feed(polar(1.f, float(phase)));
      }
    };
    auto flag = [&]() {
      for (int i = 0; i < 8; i++)
        bit(126 >> i & 1);
    };
    auto send = [&]() {
      for (int i = 0; i < 32; i++)
        bit(i % 2);
      flag();
      int ones = 0;
      for (int a : b) {
        bit(a);
        ones = a ? ones + 1 : 0;
        if (ones == 5) {
          bit(0);
          ones = 0;
        }
      }
      flag();
      flag();
    };
    b[44] ^= 1;
    send();
    assert(d.targets.empty());
    b[44] ^= 1;
    send();
    auto &t = d.targets.at("123456789");
    assert(t.lat == 40 && t.lon == -90 &&
           d.status.back() == (dir > 0 ? 'B' : 'A'));
  }
}
