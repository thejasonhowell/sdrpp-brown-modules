#include "activity.hpp"
#include <cassert>
#include <iostream>
using namespace signaldecoder;
int main() {
  int bits[288] = {};
  // TACT 0100, parity 111, slot 2.
  for (int i : {4, 14, 18, 22})
    bits[i] = 1;
  for (int j = 0; j < 20; j++)
    bits[24 + 98 + j + (j >= 10 ? 48 : 0)] = (0xc16a8 >> (19 - j)) & 1;
  for (int j = 0; j < 48; j++)
    bits[24 + 108 + j] = (0xdff57d75df5dull >> (47 - j)) & 1;
  DMR decoder;
  for (int j = 0; j < 288; j += 2)
    decoder.read(bits[j] * 2 + bits[j + 1]);
  assert(decoder.readSlot() == 2 && decoder.color(1) == 12);
  decoder.base = false;
  assert(decoder.readSlot() == 0);
  decoder.dibits[49] ^= 2;
  assert(decoder.color(1) == -1);
  assert(route(447201500).find("W9NJM input") != string::npos);
  assert(route(442500000).find("WX9PIA output") != string::npos);
  assert(route(447210000).empty());
  Hit h{1234567, 311752, 12, 0, false, true, false, 24000, 1700000000};
  filesystem::create_directories("testdir");
  if (!filesystem::exists("testdir/dmr-directory.sqlite"))
    filesystem::create_symlink("../dmr-directory.sqlite",
                               "testdir/dmr-directory.sqlite");
  {
    Activity a("testdir");
    a.erase();
    a.record = true;
    a.toggle();
    a.accept(h, 447201500);
    cout << a.latest << endl;
    assert(a.latest.find("TS ?") != string::npos &&
           a.latest.find(" s\n") == string::npos);
    h.end = false;
    h.sample += 24000;
    h.stamp++;
    a.accept(h, 447201500);
    a.accept(h, 447201500);
    h.end = true;
    h.sample += 72000;
    h.stamp += 3;
    a.accept(h, 447201500);
    assert(a.latest.find("3.00 s") != string::npos);
    a.record = false;
    a.toggle();
  }
  {
    Activity b("testdir");
    assert(!b.record);
    b.search("test01");
    assert(b.results.size() == 3);
    b.search("CI-LOCAL");
    assert(b.results.size() == 3);
    b.search("w9njm");
    assert(b.results.size() == 3);
    b.erase();
    b.search("");
    assert(b.results.empty());
  }
  cout << "DMR metadata, log and lookup tests passed" << endl;
}
