#include "peaks.hpp"
#include <cassert>
int main() {
  std::vector<float> a(200, -95);
  assert(detect(a, 0, 10, 12, 2).empty());
  a[10] = -60;
  a[11] = -53;
  a[140] = -63;
  auto p = detect(a, 1000, 10, 12, 2);
  assert(p.size() == 2 && p[0].hz == 1110 && p[0].width == 20 &&
         p[1].db == -63);
}
