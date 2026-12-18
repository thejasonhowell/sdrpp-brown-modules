#define TEST
#include "plugin.cpp"
#include <cassert>
uint32_t encode(uint32_t v) {
  uint32_t r = v >> 1;
  for (int i = 30; i >= 10; i--)
    if (r & (1u << i))
      r ^= 0x769u << (i - 10);
  v |= r << 1;
  return v | __builtin_parity(v);
}
int main() {
  for (int size : {75, 32, 16})
    for (int pol : {1, -1}) {
      Decoder d;
      auto send = [&](uint32_t w) {
        for (int j = 31; j >= 0; j--)
          for (int i = 0; i < size; i++)
            d.feed((w >> j & 1) ? pol : -pol);
      };
      send(0xaaaaaaaau);
      send(0x7cd215d8);
      send(encode((123 << 13) | (3 << 11)));
      send(encode(0x80000000u | (0x09 << 24) | (0x49 << 17)));
      send(0x7a89c197);
      send(0x7a89c197);
      assert(d.lines.size() == 1 &&
             d.lines.front().find("984 F3  HI") != string::npos);
    }
}
