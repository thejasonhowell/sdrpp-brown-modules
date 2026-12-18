#include "decode.hpp"
#include <cassert>
#include <iostream>
using namespace signaldecoder;
int main() {
  Detector d;
  double phase = 0;
  auto wave = [&](double f, int len) {
    for (int i = 0; i < len; i++) {
      phase += 2 * M_PI * f / 24000;
      d.feed(1500 * sin(phase));
    }
  };
  wave(100, 12000);
  assert(d.tone == "100.0 Hz");
  for (int i = 0; i < 2400; i++)
    d.feed(600 * (sin(2 * M_PI * 770 * i / 24000) +
                  sin(2 * M_PI * 1336 * i / 24000)));
  assert(d.digits == "5");
  int code = Detector::word(0023);
  for (int i = 0; i < 24000; i++)
    d.feed(500 * ((code >> (int(i * 134.4 / 24000) % 23) & 1) ? 1 : -1));
  assert(d.dcs == "023N / 047I");
  cout << "tones passed" << endl;
  string header = "ZCZC-WXR-RWT-017143+0015-3521600-KILX/NWS-";
  auto send = [&]() {
    double t = 0;
    for (unsigned char c : string(16, 0xab) + header)
      for (int j = 0; j < 8; j++) {
        int k = round(t);
        t += 46.08;
        wave((c >> j & 1) ? 6250. / 3 : 1562.5, int(round(t)) - k);
      }
    wave(0, 24000);
  };
  send();
  assert(d.same.empty());
  send();
  assert(d.same == header);
  cout << "SAME passed" << endl;
  Bytes b;
  for (char c : string("APRS  "))
    b.push_back(c * 2);
  b.push_back(96);
  for (char c : string("TEST0 "))
    b.push_back(c * 2);
  b.insert(b.end(), {99, 3, 240});
  string s = "!4041.00N/08935.00W>test";
  b.insert(b.end(), s.begin(), s.end());
  unsigned f = crc(b.data(), b.size(), 65535);
  b.push_back(f & 255);
  b.push_back(f >> 8);
  auto radio = [&]() {
    bool mark = false;
    int ones = 0;
    auto bit = [&](int v) {
      if (!v)
        mark = !mark;
      wave(mark ? 1200 : 2200, 20);
    };
    auto flag = [&]() {
      for (int i = 0; i < 8; i++)
        bit(126 >> i & 1);
    };
    for (int i = 0; i < 10; i++)
      flag();
    for (auto c : b)
      for (int j = 0; j < 8; j++) {
        int v = c >> j & 1;
        bit(v);
        ones = v ? ones + 1 : 0;
        if (ones == 5) {
          bit(0);
          ones = 0;
        }
      }
    flag();
    flag();
  };
  b[18] ^= 4;
  radio();
  assert(d.points.empty());
  b[18] ^= 4;
  radio();
  assert(d.points.count("TEST0-1"));
  cout << "APRS passed" << endl;
  int last = 0;
  auto mbit = [&](int value) {
    wave(value != last ? 1800 : 1200, 20);
    last = value;
  };
  for (int i = 39; i >= 0; i--)
    mbit((0x07092a446full >> i) & 1);
  unsigned char raw[14] = {1, 0x80, 0xab, 0xcd};
  auto check = crc(raw, 4, 0);
  raw[4] = check;
  raw[5] = check >> 8;
  for (int i = 0; i < 112; i++) {
    int j = i % 16 * 7 + i / 16;
    mbit(raw[j / 8] >> (j % 8) & 1);
  }
  wave(0, 100);
  assert(d.mdc.find("ABCD") != string::npos);
  cout << "MDC passed" << endl;
  unsigned char lc[12] = {0, 0, 0, 0, 0, 91, 1, 2, 3};
  int r = 0, q = 0, p = 0;
  for (int j = 0; j < 9; j++) {
    int x = lc[j] ^ p;
    p = q ^ DMR::mul(x, 14);
    q = r ^ DMR::mul(x, 56);
    r = DMR::mul(x, 64);
  }
  lc[9] = p ^ 0x96;
  lc[10] = q ^ 0x96;
  lc[11] = r ^ 0x96;
  int burst[264] = {};
  for (int j = 0; j < 96; j++) {
    int a = j < 8 ? j + 4 : 16 + (j - 8) / 11 * 15 + (j - 8) % 11;
    int x = a * 181 % 196;
    burst[x >= 98 ? x + 68 : x] = lc[j / 8] >> (7 - j % 8) & 1;
  }
  for (int j = 0; j < 48; j++)
    burst[108 + j] = (0xdff57d75df5dull >> (47 - j)) & 1;
  auto tx = [&]() {
    for (int j = 0; j < 264; j += 2)
      for (int k = 0; k < 5; k++)
        d.feed((burst[j] ? -1 : 1) * (burst[j + 1] ? 1944 : 648));
  };
  burst[4 * 181 % 196 + 68] ^= 1;
  tx();
  assert(d.dmr.empty());
  burst[4 * 181 % 196 + 68] ^= 1;
  tx();
  assert(d.dmr == "DMR TG 91   Radio 66051");
  cout << "DMR passed" << endl;
}
