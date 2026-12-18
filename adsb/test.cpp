#define TEST
#include "plugin.cpp"
#include <cassert>
int main() {
  Decoder d;
  auto send = [&](string s) {
    for (int i = 0; i < 16; i++)
      d.feed(i == 0 || i == 2 || i == 7 || i == 9 ? 1 : .01);
    for (char c : s) {
      int x = c <= '9' ? c - 48 : c - 55;
      for (int j = 3; j >= 0; j--) {
        int v = x >> j & 1;
        d.feed(v);
        d.feed(1 - v);
      }
    }
  };
  send("8D40621D58C382D690C8AC2863A6");
  assert(d.targets.empty());
  send("8D40621D58C386435CC412692AD6");
  send("8D40621D58C382D690C8AC2863A7");
  auto &t = d.targets.at("40621D");
  assert(t.alt == 38000 && abs(t.lat - 52.2572) < .001 &&
         abs(t.lon - 3.91937) < .001);
  send("8D4840D6202CC371C32CE0576098");
  assert(d.targets.at("4840D6").name == "KLM1023");
}
