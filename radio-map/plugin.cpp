#include <core.h>
#include <gui/gui.h>
#include <gui/tuner.h>
#include <signal_path/signal_path.h>
#include "../shared/mapfeed.hpp"
#include <fstream>
#include "hf.hpp"
#include <map>
#include <cmath>
using namespace std;
SDRPP_MOD_INFO{"radio_map","Local radio tracks and station map","SDR++ Brown Modules",1,5,0,1};
extern void mapOpen();
extern void mapDispose();
extern bool mapVisible();
extern double mapUpdate(const string&);
struct RadioMapPanel:ModuleManager::Instance {
    string name;
    bool on=true;
    double next=0;
    json stations=json::array();
    vector<BrownPoint> points;
    EventHandler<ImGui::WaterFall::FFTRedrawArgs> redraw;
    GridLog hf;
    string warning;
    void reload(){
        warning.clear();
        ifstream f(string(core::getRoot())+"/radio-map.json");
        if(!f){stations=json::array();return;}
        auto data=json::parse(f,nullptr,false);
        if(!data.is_array()||data.size()>2000){warning="Invalid radio-map.json";return;}
        stations=json::array();
        for(auto &r:data){
            if(!r.is_array()||r.size()!=6||!r[0].is_string()||!r[1].is_string()||
               !r[2].is_string()||!r[3].is_number()||!r[4].is_number()||!r[5].is_number()){
                warning="Skipped invalid station";continue;
            }
            stations.push_back(r);
        }
    }
    void update(){
        if(!on || ImGui::GetTime()<next)return;
        next=ImGui::GetTime()+1;
        points.clear();
        hf.read(string(core::getRoot())+"/ALL.TXT",points);
        for(auto f:core::moduleManager.getAllInterfaces<BrownFeed>("RadioMap/1")) (*f)(points);
        for(auto &[n,m]:core::moduleManager.instances){
            if(!m.instance||!m.module.info||string(m.module.info->name)!="radiosonde_decoder") continue;
            try {
                auto j=json::parse(m.instance->handleDebugCommand("get_status",""));
                if(j.value("packet_count",0)>0 && (j["lat"]!=0||j["lon"]!=0))
                    points.push_back({"Balloons",j["serial"].get<string>(),to_string(int(j["alt"].get<double>()))+" m",j["lat"],j["lon"],0,time(nullptr)});
            } catch(const exception&){}
        }
        if(!mapVisible())return;
        json rows=stations;
        for(auto&p:points)rows.push_back({p.layer,p.id,p.detail,p.lat,p.lon,p.mhz,p.stamp});
        double mhz=mapUpdate(json::array({sigpath::iqFrontEnd.operatorLocation,rows}).dump(-1,' ',false,json::error_handler_t::replace));
        if(mhz>0 && mhz<=6000 && sigpath::vfoManager.vfoExists("Radio"))
            tuner::tune(tuner::TUNER_MODE_NORMAL,"Radio",mhz*1e6);
    }
    void menu(){
        if(!on)return;
        if(ImGui::Button("Open Radio Map"))mapOpen();
        ImGui::SameLine();
        if(ImGui::Button("Reload stations"))reload();
        ImGui::Text("%zu contacts / %zu stations",points.size(),stations.size());
        if(!warning.empty())ImGui::TextUnformatted(warning.c_str());
        ImGui::TextWrapped("Start ADS-B, AIS, Signal Decoder or Radiosonde to receive tracks.");
    }
    RadioMapPanel(string n):name(n){
        reload();
        gui::menu.registerEntry(n,[](void*p){((RadioMapPanel*)p)->menu();},this,this);
        redraw={[](ImGui::WaterFall::FFTRedrawArgs,void*p){((RadioMapPanel*)p)->update();},this};
        gui::waterfall.onFFTRedraw.bindHandler(&redraw);
    }
    ~RadioMapPanel(){gui::waterfall.onFFTRedraw.unbindHandler(&redraw);gui::menu.removeEntry(name);mapDispose();}
    void enable()override{on=true;}
    void disable()override{on=false;mapDispose();}
    bool isEnabled()override{return on;}
    void postInit()override{}
};
MOD_EXPORT void _INIT_(){}
MOD_EXPORT ModuleManager::Instance *_CREATE_INSTANCE_(string n){return new RadioMapPanel(n);}
MOD_EXPORT void _DELETE_INSTANCE_(ModuleManager::Instance*p){delete p;}
MOD_EXPORT void _END_(){}
