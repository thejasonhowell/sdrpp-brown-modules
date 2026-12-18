#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <deque>
#include <map>
#include <regex>
#include <string>
#include <vector>
using namespace std;
namespace signaldecoder {
using Bytes = vector<unsigned char>;
inline unsigned crc(const unsigned char *p, int size, unsigned c) {
  while (size--) {
    c ^= *p++;
    for (int i = 0; i < 8; i++)
      c = (c >> 1) ^ ((c & 1) ? 0x8408 : 0);
  }
  return c ^ 65535;
}
struct Location {
  double lat, lon;
  time_t seen = time(nullptr);
  string info;
};
struct Packet {
  int last = 0;
  unsigned flags = 0;
  vector<int> bits;
  Bytes read(int tone) {
    flags = (flags * 2 + (last == tone)) & 255;
    last = tone;
    bits.push_back(flags & 1);
    if (bits.size() > 3400)
      bits.clear();
    if (flags != 126)
      return {};
    vector<int> raw;
    raw.swap(bits);
    if (raw.size() < 144)
      return {};
    Bytes out;
    int ones = 0, k = 0;
    for (size_t i = 0; i + 8 < raw.size(); i++) {
      if (ones == 5) {
        if (raw[i])
          return {};
        ones = 0;
        continue;
      }
      ones = raw[i] ? ones + 1 : 0;
      if (k % 8 == 0)
        out.push_back(0);
      out.back() |= raw[i] << (k++ % 8);
    }
    if (k % 8 || out.size() < 19 || crc(out.data(), out.size(), 65535) != 0xf47)
      return {};
    out.resize(out.size() - 2);
    return out;
  }
};
struct MDC {
  unsigned long long reg = 0;
  int bit = 0, left = 0, inv = 0;
  unsigned char b[14] = {};
  int read(int transition) {
    bit ^= transition;
    reg = (reg << 1) | bit;
    if (!left) {
      int errors =
          __builtin_popcountll((reg ^ 0x07092a446full) & 0xffffffffffull);
      if (errors <= 3 || errors >= 37) {
        inv = errors > 20;
        left = 112;
        fill(b, b + 14, 0);
      }
      return -1;
    }
    int pos = 112 - left, idx = pos % 16 * 7 + pos / 16;
    b[idx / 8] |= (bit ^ inv) << (idx % 8);
    if (--left == 0 && crc(b, 4, 0) == unsigned(b[4] + 256 * b[5]))
      return 256 * b[2] + b[3];
    return -1;
  }
};
struct Same {
  uint32_t shift = 0;
  int count = 0;
  string msg;
  string read(int v) {
    shift = (shift >> 1) | (unsigned(v) << 31);
    if (shift == 0x435a435a) {
      msg = "ZCZC";
      count = 0;
      return {};
    }
    if (shift == 0x4e4e4e4e && !msg.empty()) {
      msg.clear();
      return {};
    }
    if (msg.empty() || ++count < 8)
      return {};
    count = 0;
    char c = shift >> 24;
    if (c < 32 || c > 126 || msg.size() > 270) {
      msg.clear();
      return {};
    }
    msg += c;
    auto plus = msg.find('+');
    if (plus != string::npos && msg.size() == plus + 23) {
      string s;
      s.swap(msg);
      static const regex fmt("^ZCZC-[A-Z]{3}-[A-Z0-9]{3}-[0-9]{6}(-[0-9]{6})*[+"
                             "][0-9]{4}-[0-9]{7}-.{8}-$");
      if (regex_match(s, fmt))
        return s;
    }
    return {};
  }
};
// Full link control, data sync at the center of a 264-bit burst.
struct Hit {
  int src = 0, dst = 0, cc = -1, slot = 0;
  bool priv = false, end = false, base = false;
  long long sample = 0;
  time_t stamp = 0;
};
struct DMR {
  Hit hit;
  bool base = false;
  deque<int> cach;
  static int parity(int b) {
    int matrix[] = {0x8eb, 0x93e, 0xa97, 0xdc6, 0x367, 0x6cd, 0xd99, 0x3da};
    int p = 0;
    for (int j = 0; j < 8; j++)
      if (b & (1 << j))
        p ^= matrix[j];
    return p;
  }
  int readSlot() {
    if (!base || cach.size() != 12)
      return 0;
    int code = 0;
    for (int i : {0, 4, 8, 12, 14, 18, 22})
      code = code * 2 + ((cach[i / 2] >> (1 - i % 2)) & 1);
    int checks = (code & 64 ? 5 : 0) ^ (code & 32 ? 7 : 0) ^
                 (code & 16 ? 6 : 0) ^ (code & 8 ? 3 : 0);
    return (code & 7) == checks ? 1 + ((code >> 5) & 1) : 0;
  }
  int color(int type) {
    int field = 0;
    for (int i : {49, 50, 51, 52, 53, 78, 79, 80, 81, 82})
      field = 4 * field + dibits[i];
    int info = field >> 12;
    return (info & 15) == type && (field & 4095) == parity(info) ? info >> 4
                                                                 : -1;
  }

  uint64_t sync = 0;
  int wait = 0;
  deque<int> dibits;
  static int mul(int v, int n) {
    int p = 0;
    while (n) {
      if (n & 1)
        p ^= v;
      v = (v << 1) ^ ((v & 128) ? 0x11d : 0);
      n >>= 1;
    }
    return p;
  }
  string read(int d) {
    dibits.push_back(d);
    if (dibits.size() > 132) {
      cach.push_back(dibits.front());
      if (cach.size() > 12)
        cach.pop_front();
      dibits.pop_front();
    }
    sync = ((sync << 2) | d) & 0xffffffffffffull;
    if (sync == 0xdff57d75df5dull || sync == 0xd5d7f77fd757ull) {
      base = sync == 0xdff57d75df5dull;
      wait = 55;
    }
    if (!wait || --wait || dibits.size() < 132)
      return {};
    unsigned char data[12] = {};
    int k = 0;
    for (int i = 4; i <= 131; i++) {
      if (i % 15 == 0 || i % 15 > 11)
        continue;
      int p = i * 181 % 196;
      if (p >= 98)
        p += 68;
      data[k / 8] |= ((dibits[p / 2] >> (1 - p % 2)) & 1) << (7 - k % 8);
      k++;
    }
    for (int mask : {0x96, 0x99}) {
      bool ok = true;
      for (int factor : {2, 4, 8}) {
        int r = 0;
        for (int j = 0; j < 12; j++)
          r = mul(r, factor) ^ data[j] ^ (j >= 9 ? mask : 0);
        if (r)
          ok = false;
      }
      int type = data[0] & 63;
      if (!ok || (type != 0 && type != 3))
        continue;
      int dst = data[3] * 65536 + data[4] * 256 + data[5],
          src = data[6] * 65536 + data[7] * 256 + data[8];
      if (src && dst)
        hit = {src,        dst,       color(mask == 0x96 ? 1 : 2),
               readSlot(), type == 3, mask == 0x99,
               base};
      if (src && dst)
        return "DMR " + string(type ? "private " : "TG ") + to_string(dst) +
               "   Radio " + to_string(src) + (mask == 0x99 ? " end" : "");
    }
    return {};
  }
};
struct Detector {
  map<string, Location> points;
  deque<string> log;
  map<string, long long> recent;
  string tone, dcs, digits, same, dmr, mdc, packet, lastSame;
  long long n = 0, when = 0;
  int rate = 24000;
  double dc = 0;
  float hist[64] = {};
  vector<float> audio, sub;
  Packet ax[10];
  MDC ms[10][2];
  Same wx[12];
  DMR slots[5];
  deque<Hit> hits;
  int wxClock = 0, dcClock = 0;
  uint64_t words[8] = {};
  double sums[8] = {};
  int stable = 0;
  char lastKey = 0;
  void note(string s) {
    if (s.empty() || (recent.count(s) && n - recent[s] < rate))
      return;
    if (recent.size() > 128)
      recent.clear();
    recent[s] = n;
    char t[20];
    time_t now = time(nullptr);
    tm local;
    localtime_r(&now, &local);
    strftime(t, sizeof t, "%H:%M:%S", &local);
    log.push_front(string(t) + "  " + s);
    if (log.size() > 25)
      log.pop_back();
  }
  void aprs(const Bytes &b) {
    if (b.size() < 17)
      return;
    int i = 0;
    string call;
    do {
      if (i + 7 > int(b.size()) || i >= 70)
        return;
      if (!i) {
        i += 7;
        continue;
      }
      if (i == 7) {
        for (int j = 0; j < 6; j++) {
          int c = b[i + j] >> 1;
          if (c != 32) {
            if (!isalnum(c))
              return;
            call += char(c);
          }
        }
        int ss = (b[13] >> 1) & 15;
        if (ss)
          call += "-" + to_string(ss);
      }
      i += 7;
    } while (!(b[i - 1] & 1));
    if (i + 2 >= int(b.size()) || b[i] != 3 || b[i + 1] != 240 || call.empty())
      return;
    string body(b.begin() + i + 2, b.end());
    for (char &c : body)
      if (c < 32 || c > 126)
        c = ' ';
    packet = call + "  " + body;
    note(packet);
    if (body.empty()) return;
    if (body[0] == ':' && points.count(call))
      points[call].info = body;
    if (body[0] == '/' || body[0] == '@') {
      if (body.size() < 9)
        return;
      body.erase(1, 7);
    }
    if (string("!=/@").find(body[0]) == string::npos || body.size() < 14)
      return;
    if (body[1] == '/' || body[1] == 92 || isalpha(body[1])) {
      int code[2] = {};
      for (int j = 0; j < 8; j++) {
        int v = body[2 + j] - 33;
        if (v < 0 || v >= 91)
          return;
        code[j / 4] = code[j / 4] * 91 + v;
      }
      double lat = 90 - code[0] / 380926., lon = code[1] / 190463. - 180;
      if (abs(lat) <= 90 && abs(lon) <= 180 && points.size() < 500)
        points[call] = {lat, lon, time(nullptr), body};
      return;
    }
    if (body.size() < 20)
      return;
    double lat, lon;
    char ns, ew;
    int a, c;
    double m, l;
    if (sscanf(body.c_str() + 1, "%2d%5lf%c%*c%3d%5lf%c", &a, &m, &ns, &c, &l,
               &ew) != 6 ||
        m < 0 || m >= 60 || l < 0 || l >= 60 || (ns != 'N' && ns != 'S') ||
        (ew != 'W' && ew != 'E'))
      return;
    lat = (a + m / 60) * (ns == 'N' ? 1 : -1);
    lon = (c + l / 60) * (ew == 'E' ? 1 : -1);
    if (abs(lat) <= 90 && abs(lon) <= 180 && points.size() < 500)
      points[call] = {lat, lon, time(nullptr), body};
  }
  static double power(const float *x, int len, double hz, int sr) {
    double w = 2 * cos(2 * M_PI * hz / sr), a = 0, b = 0;
    for (int i = 0; i < len; i++) {
      double z = x[i] + w * a - b;
      b = a;
      a = z;
    }
    return max(0., a * a + b * b - w * a * b) * 2 / len / len;
  }
  void tones() {
    double f[] = {697, 770, 852, 941, 1209, 1336, 1477, 1633}, total = 0;
    for (auto x : audio)
      total += x * x;
    total /= audio.size();
    int key = 0;
    for (int g : {0, 4}) {
      double best = 0, next = 0;
      int idx = 0;
      for (int j = 0; j < 4; j++) {
        auto p = power(audio.data(), audio.size(), f[g + j], rate);
        if (p > best) {
          next = best;
          best = p;
          idx = j;
        } else
          next = max(next, p);
      }
      if (best < max(100., total * .21) || next > best * .18) {
        key = -1;
        break;
      }
      key = 4 * key + idx;
    }
    if (key < 0) {
      lastKey = 0;
      stable = 0;
    } else {
      char c = "123A456B789C*0#D"[key];
      if (c != lastKey) {
        lastKey = c;
        stable = 0;
      }
      if (++stable == 2) {
        digits += c;
        if (digits.size() > 32)
          digits.erase(0, 1);
        note("DTMF " + digits);
      }
    }
    audio.clear();
  }
  void ctcss() {
    double best = 0, total = 0, found = 0;
    for (auto x : sub)
      total += x * x;
    total /= sub.size();
    for (double f :
         {67.,   69.3,  71.9,  74.4,  77.,   79.7,  82.5,  85.4,  88.5,
          91.5,  94.8,  97.4,  100.,  103.5, 107.2, 110.9, 114.8, 118.8,
          123.,  127.3, 131.8, 136.5, 141.3, 146.2, 151.4, 156.7, 159.8,
          162.2, 165.5, 167.9, 171.3, 173.8, 177.3, 179.9, 183.5, 186.2,
          189.9, 192.8, 196.6, 199.5, 203.5, 206.5, 210.7, 218.1, 225.7,
          229.1, 233.6, 241.8, 250.3, 254.1}) {
      double p = power(sub.data(), sub.size(), f, 1000);
      if (p > best) {
        best = p;
        found = f;
      }
    }
    if (best > max(200., total * .10)) {
      char s[40];
      snprintf(s, 40, "%.1f Hz", found);
      if (tone != s)
        note("CTCSS " + string(s));
      tone = s;
    } else
      tone.clear();
    sub.clear();
  }
  static int word(int code) {
    int v = 2048 | code, k = 12;
    for (int mask : {159, 318, 227, 454, 275, 185, 493, 474, 436, 360, 79}) {
      v |= (__builtin_parity(code & mask) ^ ((0x63a >> (k - 12)) & 1)) << k;
      k++;
    }
    return v;
  }
  void digital(int i) {
    auto &w = words[i];
    w = (w >> 1) | (uint64_t(sums[i] > 0) << 45);
    sums[i] = 0;
    if ((w & 0x7fffff) != (w >> 23))
      return;
    int c = w & 511;
    if (word(c) != (w & 0x7fffff))
      return;
    static const string list =
        " 023 025 026 031 032 036 043 047 051 053 054 065 071 072 073 074 114 "
        "115 116 122 125 131 132 134 143 145 152 155 156 162 165 172 174 205 "
        "212 223 225 226 243 244 245 246 251 252 255 261 263 265 266 271 274 "
        "306 311 315 325 331 332 343 346 351 356 364 365 371 411 412 413 423 "
        "431 432 445 446 452 454 455 462 464 465 466 503 506 516 523 526 532 "
        "546 565 606 612 624 627 631 632 645 654 662 664 703 712 723 731 732 "
        "734 743 754 ";
    char s[8];
    snprintf(s, 8, "%03o", c);
    if (list.find(" " + string(s) + " ") != string::npos) {
      string pair = string(s) + "N";
      unsigned inverse = word(c) ^ 0x7fffff;
      for (int j = 0; j < 23; j++) {
        int alt = inverse & 511;
        char t[8];
        snprintf(t, 8, "%03o", alt);
        if (word(alt) == int(inverse) &&
            list.find(" " + string(t) + " ") != string::npos) {
          pair += " / " + string(t) + "I";
          break;
        }
        inverse = (inverse >> 1) | ((inverse & 1) << 22);
      }
      if (dcs != pair)
        note("DCS " + pair);
      dcs = pair;
      when = n;
    }
  }
  void feed(double input) {
    n++;
    dc += .003 * (input - dc);
    float x = input - dc;
    hist[n % 64] = x;
    audio.push_back(x);
    if (audio.size() == 480)
      tones();
    double sum = 0;
    for (int j = 0; j < 5; j++)
      sum += hist[(n - j) & 63];
    string id = slots[n % 5].read((sum < 0 ? 2 : 0) + (abs(sum) > 6000));
    if (!id.empty()) {
      auto h = slots[n % 5].hit;
      h.sample = n;
      h.stamp = time(nullptr);
      if (!hits.empty() && n - hits.back().sample < 10) {
        auto &prev = hits.back();
        if (prev.cc < 0)
          prev.cc = h.cc;
        if (!prev.slot)
          prev.slot = h.slot;
      } else {
        if (hits.size() >= 128)
          hits.pop_front();
        hits.push_back(h);
      }
      dmr = id;
      note(id);
    }
    for (auto &s : sums)
      s += x;
    int old = dcClock;
    dcClock = (dcClock + 56) % 10000;
    if (old / 1250 != dcClock / 1250)
      digital(dcClock / 1250);
    if (n - when > 18000)
      dcs.clear();
    if (n % 24 == 0) {
      double v = 0;
      for (int j = 0; j < 24; j++)
        v += hist[(n - j) & 63];
      sub.push_back(v / 24);
      if (sub.size() == 500)
        ctcss();
    }
    int prev = wxClock;
    wxClock = (wxClock + 6250) % 288000;
    bool weather = prev / 24000 != wxClock / 24000;
    if (n % 2 && !weather)
      return;
    float buf[46];
    for (int j = 0; j < (weather ? 46 : 20); j++)
      buf[j] = hist[(n - j) & 63];
    if (weather) {
      auto a = wx[wxClock / 24000].read(power(buf, 46, 2083.333, rate) >
                                        power(buf, 46, 1562.5, rate));
      if (!a.empty()) {
        if (a == lastSame && n - lastAlert > rate / 2 &&
            n - lastAlert < rate * 8) {
          same = a;
          note("SAME " + a);
        } else if (a != lastSame || n - lastAlert >= rate * 8) {
          lastSame = a;
          lastAlert = n;
        }
      }
    }
    if (n % 2 == 0) {
      int i = n / 2 % 10;
      double low = power(buf, 20, 1200, rate);
      auto frame = ax[i].read(power(buf, 20, 2200, rate) > low);
      if (!frame.empty())
        aprs(frame);
      int v = power(buf, 20, 1800, rate) > low;
      for (int j = 0; j < 2; j++) {
        int num = ms[i][j].read(v ^ j);
        if (num >= 0) {
          char t[48];
          snprintf(t, 48, "MDC1200  %04X  op %02X", num, ms[i][j].b[0]);
          mdc = t;
          note(mdc);
        }
      }
    }
  }
  long long lastAlert = 0;
};
} // namespace signaldecoder
