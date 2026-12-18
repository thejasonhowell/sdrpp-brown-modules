#define Decoder pocsag_rx_Decoder
#define Receiver pocsag_rx_Receiver
#define MODULE_ID "pocsag_rx"
#define DESCRIPTION                                                             \
  "POCSAG • Tune the channel center. Decode only authorized paging traffic. " \
  "Memory only."
#define IQ_RATE 38400
#define IQ_BW 16000
#define MIN_RATE 38400
#include "../shared/common.hpp"
struct Parser {
  uint32_t reg = 0;
  int count = -1, word = 0;
  bool inverted = false;
  int address = -1, function = 0, held = 0, nb = 0;
  string alpha, numeric;
  static bool valid(uint32_t w) {
    if (__builtin_parity(w))
      return false;
    unsigned v = w >> 1;
    for (int i = 30; i >= 10; i--)
      if (v & (1u << i))
        v ^= 0x769u << (i - 10);
    return v == 0;
  }
  string finish() {
    if (address < 0)
      return {};
    string s = to_string(address) + " F" + to_string(function) + "  " +
               (function == 0 ? numeric : alpha);
    alpha.clear();
    numeric.clear();
    held = nb = 0;
    address = -1;
    return s;
  }
  string bit(int v) {
    reg = (reg << 1) | v;
    if (count < 0 || word == 16) {
      if (reg == 0x7cd215d8 || reg == 0x832dea27) {
        inverted = reg != 0x7cd215d8;
        count = word = 0;
      } else if (word == 16 && ++count >= 32) {
        count = -1;
        word = 0;
        return finish();
      }
      return {};
    }
    if (++count != 32)
      return {};
    count = 0;
    int frame = word++ / 2;
    uint32_t w = inverted ? ~reg : reg;
    if (!valid(w)) {
      count = -1;
      word = 0;
      alpha = numeric = "";
      address = -1;
      nb = held = 0;
      return {};
    }
    if (w == 0x7a89c197)
      return finish();
    if (!(w >> 31)) {
      string s = finish();
      address = ((w >> 13) << 3) + frame;
      function = (w >> 11) & 3;
      return s;
    }
    if (address < 0)
      return {};
    for (int j = 30; j >= 11; j--) {
      int b = (w >> j) & 1;
      held |= b << nb;
      if (++nb == 7) {
        if (held >= 32 && held < 127)
          alpha += char(held);
        held = nb = 0;
      }
    }
    for (int i = 30; i >= 14; i -= 4) {
      int k = 0;
      for (int j = 0; j < 4; j++)
        k |= ((w >> (i - j)) & 1) << j;
      numeric += "0123456789*U -]["[k];
    }
    if (numeric.size() > 500)
      return finish();
    return {};
  }
};
struct Decoder : Output {
  Parser readers[3][5];
  int n = 0;
  float hist[75] = {};
  map<string, int> seen;
  void feed(float v) {
    hist[n % 75] = v;
    for (int k = 0; k < 3; k++) {
      int size = k == 0 ? 75 : k == 1 ? 32 : 16;
      for (int j = 0; j < 5; j++)
        if (n % size == j * size / 5) {
          double sum = 0;
          for (int i = 0; i < size; i++)
            sum += hist[(n + 75 - i) % 75];
          auto msg = readers[k][j].bit(sum > 0);
          if (!msg.empty()) {
            if (seen.size() > 120)
              seen.clear();
            if (!seen.count(msg) || n - seen[msg] > 38400) {
              status = to_string(38400 / size) + " baud";
              event(status + "  " + msg);
              seen[msg] = n;
            }
          }
        }
    }
    if (++n >= 1200000000) {
      n = 0;
      seen.clear();
    }
  }
  void ui() {}
};
#ifndef TEST
#include "../shared/module.hpp"
#endif
