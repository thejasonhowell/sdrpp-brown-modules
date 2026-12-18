#define TEST
#include "plugin.cpp"
#include <cassert>
int main() {
  Decoder d;
  double phase = .42;
  int prev = 1;
  auto byte = [&](int v) {
    for (int j = 0; j < 8; j++) {
      int bit = v >> j & 1;
      double f = bit == prev ? 2400. : 1200.;
      prev = bit;
      for (int i = 0; i < 10; i++) {
        phase += 2 * M_PI * f / 24000;
        d.feed(.7 + .2 * sin(phase));
      }
    }
  };
  auto send = [&](int corrupt) {
    for (int i = 0; i < 16; i++)
      byte(255);
    for (int v : {171, 42, 22, 22, 1})
      byte(v);
    unsigned c = 0;
    string msg = "2.N12345A!H11";
    msg += char(2);
    msg += "TEST";
    msg += char(3);
    for (int v : msg) {
      if (!__builtin_parity(v))
        v |= 128;
      byte(v);
      c = crc16(c, v);
    }
    byte((c & 255) ^ corrupt);
    byte(c >> 8);
    byte(127);
    byte(255);
  };
  send(1);
  assert(d.lines.empty());
  send(0);
  assert(d.lines.size() == 1 && d.lines[0].find("TEST") != string::npos);
}
