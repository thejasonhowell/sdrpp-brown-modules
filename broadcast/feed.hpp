#pragma once
#include <string>
#include <array>
#include <functional>
struct BroadcastReport {
    double hz=0;
    std::string station,ps;
    int pi=-1,mask=0;
    bool sync=false;
    double mer=0;
    std::array<std::string,8> formats{};
};
struct BroadcastLink {
    std::function<BroadcastReport()> read;
    std::function<void(int)> select;
};
