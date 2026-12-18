#define TEST
#include "plugin.cpp"
#include <cassert>
int main() {
  Decoder d;
  auto send = [&](int n, bool k) {
    for (int i = 0; i < n * 780; i++)
      d.feed(k ? sin(2 * M_PI * 700 * i / 12000) : 0);
  };
  for (char c : string("... --- ...")) {
    if (c == ' ')
      send(2, false);
    else {
      send(c == '-' ? 3 : 1, true);
      send(1, false);
    }
  }
  send(7, false);
  assert(d.text == "SOS ");
}
