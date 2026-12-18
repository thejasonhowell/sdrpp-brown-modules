#define TEST
#include "plugin.cpp"
#include <cassert>
int main() {
  Decoder d;
  double p = 0;
  for (int i = 0; i < 30000; i++) {
    auto j = i % 6000;
    p += 2 * M_PI * (j >= 1200 && j < 1500 ? 2300 : 1500) / 12000;
    d.feed(.6 * sin(p));
  }
  assert(d.locked && abs(d.offset - 216) < 4 && d.pixels[3] > 235 &&
         d.pixels[900] < 20);
  d.shift(0);
  assert(d.pixels[3] < 20 && d.pixels[648] > 235);
}
