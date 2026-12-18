#pragma once
#include <functional>
#include <string>
#include <vector>
struct BrownPoint {
    std::string layer, id, detail;
    double lat, lon, mhz;
    long long stamp;
};
using BrownFeed = std::function<void(std::vector<BrownPoint>&)>;
