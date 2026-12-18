#define TEST
#include "plugin.cpp"
#include <cassert>
int main() {
  Decoder noise;
  unsigned state = 7;
  for (int i = 0; i < 120000; i++) {
    state = 1664525 * state + 1013904223;
    noise.feed(int(state) / 2147483648.);
  }
  assert(noise.row == 0);
  Decoder d;
  double phase = 0;
  for (int i = 0; i < 5359 * 5; i++) {
    double ms = fmod(i / 12., 446.446);
    double f = ms < 4.862     ? 1200
               : ms < 5.434   ? 1500
               : ms < 152.438 ? 2300
               : ms < 299.442 ? 1900
                              : 1500;
    phase += 2 * M_PI * f / 12000;
    d.feed(.8 * sin(phase));
  }
  assert(d.row >= 4);
  assert(d.pixels[150] < 10 && d.pixels[151] > 245 &&
         abs(d.pixels[152] - 128) < 5);
}
