#define TEST
#include "plugin.cpp"
#include <cassert>
int main() {
  Decoder d;
  int bits[60] = {};
  for (int j : {5, 6, 11, 12, 15, 17, 20, 25, 30, 32, 35, 36, 40, 41, 52})
    bits[j] = 1;
  for (int sec = -1; sec < 60; sec++) {
    int len = sec == 0                     ? 0
              : sec == -1 || sec % 10 == 9 ? 770
              : bits[sec]                  ? 470
                                           : 170;
    for (int i = 0; i < 12000; i++) {
      bool on = i >= 360 && i < 360 + 12 * len;
      d.feed(1 + .15 * (on ? sin(2 * M_PI * 100 * i / 12000) : 0) +
             .1 * sin(2 * M_PI * 600 * i / 12000));
    }
  }
  assert(d.last == "2026  Day 335    11:56 UTC");
}
