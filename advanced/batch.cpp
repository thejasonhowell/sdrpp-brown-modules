#include "../shared/common.hpp"
#include <chrono>
#include <regex>
#include "../shared/mapfeed.hpp"
#define BATCH_CAPTURE
#include <future>
#include <memory>
#include <dlfcn.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#include <crt_externs.h>
#include <imgui.h>
#if defined(WSPR)
#define MODULE_ID "wspr_rx"
#define DESCRIPTION "USB • 1500 Hz audio • arm before an even UTC minute. Uses WSJT-X wsprd."
#define AUDIO
#define Decoder BrownWSPR
#define Receiver BrownWSPRReceiver
#elif defined(ISM)
#define MODULE_ID "ism_rx"
#define DESCRIPTION "433.920 MHz • rtl_433 weather and sensor packets • four-second batches."
#define COMPLEX_INPUT
#define IQ_RATE 250000
#define IQ_BW 230000
#define MIN_RATE 250000
#define Decoder BrownISM
#define Receiver BrownISMReceiver
#else
#define MODULE_ID "uat_rx"
#define DESCRIPTION "978 MHz UAT • aircraft and FIS-B • use 2.4 MS/s or higher. Experimental."
#define COMPLEX_INPUT
#define IQ_RATE 2083334
#define IQ_BW 2000000
#define MIN_RATE 2200000
#define Decoder BrownUAT
#define Receiver BrownUATReceiver
#endif
struct Decoder:Output {
    using Buffer=vector<unsigned char>;
    Buffer block;
    future<string> result;
    long long frame=-1;
    double dial=14.0956;
    static string decode(Buffer b,double freq,long long stamp){
        Dl_info info{};
        if(!dladdr((void*)&decode,&info))return "Cannot locate decoder";
        auto folder=filesystem::path(info.dli_fname).parent_path();
        string helper=(folder/"decode.py").string(),mode=MODULE_ID;
        auto tmp=(filesystem::temp_directory_path()/"sdrpack-XXXXXX").string();
        if(!mkdtemp(tmp.data()))return "Temporary folder failed";
        string path=tmp+"/in",out=tmp+"/out",f=to_string(freq),t=to_string(stamp);
        ofstream(path,ios::binary).write((const char*)b.data(),b.size());
        string py="/usr/bin/python3";
        char *args[]={py.data(),(char*)"-I",helper.data(),mode.data(),tmp.data(),f.data(),t.data(),nullptr};
        pid_t pid;
        string text="Decoder failed. Check Python and helper paths.";
        if(!posix_spawn(&pid,py.c_str(),nullptr,nullptr,args,*_NSGetEnviron())){
            int status;
            while(waitpid(pid,&status,0)<0&&errno==EINTR){}
            ifstream r(out);
            if(r)text=string(istreambuf_iterator<char>(r),{});
        }
        error_code ec;filesystem::remove_all(tmp,ec);
        return text;
    }
    map<string,BrownPoint> heard;
    void submit(){
        poll();
        if(!result.valid())result=async(launch::async,decode,move(block),dial,frame);
        block.clear();
    }
#ifdef AUDIO
    void feed(float v){
        if(block.empty()){
            auto now=chrono::duration_cast<chrono::milliseconds>(chrono::system_clock::now().time_since_epoch()).count();
            if(now/120000==frame||now%120000>250)return;
            frame=now/120000;
        }
        short s=short(clamp(v*30000.f,-32767.f,32767.f));
        block.push_back(s&255);block.push_back((unsigned short)s>>8);
        if(block.size()>=114*24000)submit();
    }
#else
    void feed(complex<float> z){
        for(float v:{z.real(),z.imag()})block.push_back(clamp(127.5f+v*127.f,0.f,255.f));
        if(block.size()>=IQ_RATE*8)submit();
    }
#endif
    void ui(){
#ifdef AUDIO
        ImGui::InputDouble("Dial MHz",&dial,0,0,"%.6f");
        status=block.empty()?"Waiting for even UTC minute":to_string(block.size()/24000)+" of 114 seconds";
#else
        status=to_string(block.size()*100/(8*IQ_RATE))+"% captured";
#endif
        poll();
    }
    void poll(){
        if(result.valid()&&result.wait_for(chrono::seconds(0))==future_status::ready){
            istringstream r(result.get());string s;
            while(getline(r,s))if(!s.empty()&&s!="<DecodeFinished>"){
                event(s.substr(0,400));
#ifdef WSPR
                static const regex spot(R"(([0-9]+\.[0-9]+)\s+[+-]?[0-9]+\s+([A-Z0-9/]{3,16})\s+([A-R]{2}[0-9]{2})\s+)");
                smatch m;
                if(regex_search(s,m,spot)){
                    string g=m[3],call=m[2];
                    heard[call]={"HF",call,"WSPR "+g,(g[1]-'A')*10+g[3]-'0'-89.5,
                      (g[0]-'A')*20+(g[2]-'0')*2-179.0,atof(m[1].str().c_str()),time(nullptr)};
                    if(heard.size()>500)heard.erase(heard.begin());
                }
#endif
            }
        }
    }
};
#include "../shared/module.hpp"
