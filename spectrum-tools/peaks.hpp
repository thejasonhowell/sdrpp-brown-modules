#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
struct Peak {
  double hz, db, width;
};
inline std::vector<Peak> detect(std::vector<float> a, double start, double step,
                                int threshold, int limit) {
  std::vector<Peak> out;
  if (a.size() < 12 || step <= 0)
    return out;
  for (auto &v : a)
    if (!std::isfinite(v))
      v = -180;
  auto b = a;
  auto it = b.begin() + b.size() / 3;
  std::nth_element(b.begin(), it, b.end());
  float floor = *it;
  if (floor <= -300)
    return out;
  for (int i = 1; i < int(a.size()) - 1;) {
    if (a[i] < floor + threshold) {
      i++;
      continue;
    }
    int lo = i, pk = i, hi = i;
    while (i < int(a.size()) && i - hi < 5) {
      if (a[i] > a[pk])
        pk = i;
      if (a[i] >= floor + threshold - 4)
        hi = i;
      i++;
    }
    out.push_back({start + pk * step, a[pk], (hi - lo + 1) * step});
  }
  std::sort(out.begin(), out.end(),
            [](auto &x, auto &y) { return x.db > y.db; });
  if (out.size() > limit)
    out.resize(limit);
  return out;
}
