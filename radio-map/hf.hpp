#pragma once
#include <regex>
#include <fstream>
#include <map>
#include "../shared/mapfeed.hpp"
class GridLog {
    std::streamoff pos=0;
    std::map<std::string,BrownPoint> heard;
    std::regex pattern{R"(([0-9]+\.[0-9]+)\s+Rx\s+(FT8|FT4|WSPR)\s+.*\s([A-Z0-9/]{3,16})\s+([A-R]{2}[0-9]{2})\s*$)"};
public:
    void read(const std::string& path,std::vector<BrownPoint>& out) {
        std::ifstream f(path,std::ios::ate);
        if(!f)return;
        std::streamoff end=f.tellg();
        if(pos>end||end-pos>65536)pos=std::max<std::streamoff>(0,end-65536);
        f.seekg(pos);
        std::string line;
        while(std::getline(f,line)&&!f.eof()){
            pos=f.tellg();
            std::smatch m;
            if(line.size()>300||!std::regex_search(line,m,pattern))continue;
            std::string g=m[4],id=m[3];
            heard[id]={"HF",id,m[2].str()+" "+g,(g[1]-'A')*10+g[3]-'0'-89.5,
                        (g[0]-'A')*20+(g[2]-'0')*2-179.0,atof(m[1].str().c_str()),time(nullptr)};
            if(heard.size()>500)heard.erase(heard.begin());
        }
        for(auto &p:heard)out.push_back(p.second);
    }
};
