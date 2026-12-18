#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <deque>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>
using namespace std;
struct Output {
  deque<string> lines;
  string status = "Waiting for signal";
  void event(string s) {
    if (s.empty())
      return;
    time_t t = time(nullptr);
    tm a;
    localtime_r(&t, &a);
    char b[20];
    strftime(b, 20, "%H:%M:%S  ", &a);
    lines.push_front(b + s);
    if (lines.size() > 100)
      lines.pop_back();
  }
};
inline double energy(const float *x, int n, double f, int sr = 12000) {
  double w = 2 * cos(2 * M_PI * f / sr), a = 0, b = 0;
  for (int i = 0; i < n; i++) {
    double q = x[i] + w * a - b;
    b = a;
    a = q;
  }
  return max(0., a * a + b * b - w * a * b) * 4 / (n * n);
}
inline int bits(const vector<int> &b, int start, int n) {
  int v = 0;
  for (int i = 0; i < n; i++)
    v = v * 2 + b[start + i];
  return v;
}
