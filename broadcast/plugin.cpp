#include <core.h>
#include <gui/gui.h>
#include <gui/tuner.h>
#include <signal_path/signal_path.h>
#include <fstream>
#include <filesystem>
#include <set>
#include "analysis.hpp"
#include "feed.hpp"
SDRPP_MOD_INFO{"broadcast_survey","Stitched spectrum, FM survey and AM guide","SDR++ Brown Modules",1,7,0,1};
using namespace std;
namespace {
string stamp(){
    char b[36];auto t=time(nullptr);tm a;localtime_r(&t,&a);
    strftime(b,sizeof b,"%Y%m%d-%H%M%S",&a);return b;
}
string label(double f){char b[24];snprintf(b,24,"%.3f",f/1e6);return b;}
string safe(string s){
    for(char& c:s)if(c<32||c=='/'||c=='\\')c=' ';
    return s.substr(0,50);
}
struct Survey:ModuleManager::Instance {
    using Args=ImGui::WaterFall::FFTRedrawArgs;
    enum Mode{Idle,Stitch,FM,HD,AM};
    Mode mode=Idle;
    string name,notice;
    bool enabled=true,all=false;
    int dwell=10,index=0,threshold=8;
    double lo=88,hi=108,original=0,oldCenter=0,oldView=0,oldZoom=0,next=0,expected=0,step=0;
    Panorama pano;
    vector<double> plan;
    json results=json::array(),previous=json::array();
    map<int,string> known;
    filesystem::path root=core::getRoot();
    EventHandler<Args> redraw;
    BroadcastLink* link(){
        return static_cast<BroadcastLink*>(core::moduleManager.getInterface("HD Radio","Broadcast/1"));
    }
    double freq(){return gui::waterfall.getCenterFrequency()+sigpath::vfoManager.getOffset("Radio");}
    void tune(double f){tuner::centerTuning("Radio",f);}
    Survey(string n):name(n){
        ifstream file(root/"frequency_manager_config.json");
        if(file){
            auto j=json::parse(file,nullptr,false);
            if(j.is_object())for(auto &list:j["lists"])
                if(list.is_object()&&list["bookmarks"].is_object())for(auto& b:list["bookmarks"].items())
                    if(b.value().is_object()&&b.value()["frequency"].is_number()){
                        double hz=b.value()["frequency"].get<double>();
                        if((hz>=530000&&hz<=1700000)||(hz>=88000000&&hz<=108000000))known[hz]=b.key();
                    }
        }
        for(auto &p:map<int,string>{{670,"WSCR"},{720,"WGN"},{780,"WBBM"},{890,"WLS"}})
            known.emplace(p.first*1000,p.second+" Chicago");
        ifstream last(root/"broadcast-last.json");
        if(last){auto j=json::parse(last,nullptr,false);if(j.is_array())results=j;}
        gui::menu.registerEntry(n,[](void*p){((Survey*)p)->draw();},this,this);
        redraw={[](Args a,void*p){((Survey*)p)->tick(a);},this};
        gui::waterfall.onFFTRedraw.bindHandler(&redraw);
    }
    void advance(){
        expected=plan[index];tune(expected);
        next=ImGui::GetTime()+(mode==HD?dwell:mode==Stitch?.55:.65);
    }
    void start(Mode m){
        notice.clear();
        if(!gui::mainWindow.isPlaying()||!sigpath::vfoManager.vfoExists("Radio")){
            notice="Start Brown with a Radio VFO first.";return;
        }
        if(m==HD&&(!link()||link()->read().hz==0)){notice="Start the HD Radio module first.";return;}
        oldCenter=gui::waterfall.getCenterFrequency();original=freq();
        oldZoom=gui::waterfall.getViewBandwidth();oldView=gui::waterfall.getViewOffset();
        step=gui::waterfall.getBandwidth()*.7;
        if(step<10000||!isfinite(step)){notice="Check source bandwidth.";return;}
        plan.clear();
        if(m==Stitch){
            if(!(lo>=.01&&hi>lo&&hi<=6000&&(hi-lo)*1e6<=step*500)){
                notice="Choose a valid range within 500 steps.";return;
            }
            pano.clear(lo*1e6,hi*1e6);
            int count=max(1,int(ceil((hi-lo)*1e6/step)));
            for(int i=0;i<count;i++)plan.push_back((lo+(hi-lo)*(i+.5)/count)*1e6);
        }else{
            if(m==AM)for(int k=530;k<=1700;k+=10)plan.push_back(k*1000.);
            else for(int k=881;k<=1079;k+=2)plan.push_back(k*100000.);
            previous=results;results=json::array();
        }
        gui::waterfall.setViewBandwidth(gui::waterfall.getBandwidth());
        mode=m;index=0;advance();
    }
    void finish(bool restore){
        if(mode==Idle)return;
        auto was=mode;mode=Idle;
        if(restore&&sigpath::vfoManager.vfoExists("Radio")){
            tune(oldCenter);tuner::normalTuning("Radio",original);
        }
        gui::waterfall.setViewBandwidth(oldZoom);gui::waterfall.setViewOffset(oldView);
        notice=to_string(index)+" / "+to_string(plan.size())+" steps";
        if(was==Stitch){
            ofstream o(root/("spectrum-"+stamp()+".csv"));
            o<<"frequency_hz,display_db\n";
            for(int i=0;i<Panorama::N;i++)if(pano.weight[i])o<<llround(pano.low+(pano.high-pano.low)*(i+.5)/Panorama::N)<<","<<pano.data[i]<<"\n";
            notice+=o?" • CSV saved":" • save failed";
        }else if(!results.empty()){
            string data=results.dump(2,' ',false,json::error_handler_t::replace);
            ofstream o(root/("survey-"+stamp()+".json"));o<<data;
            ofstream last(root/"broadcast-last.json");last<<data;
            notice+=o&&last?" • survey saved":" • save failed";
        }else results=previous;
    }
    void tick(Args a){
        if(mode==Idle)return;
        if(!gui::mainWindow.isPlaying()||!sigpath::vfoManager.vfoExists("Radio")){finish(true);return;}
        if(ImGui::GetTime()<next)return;
        if(abs(freq()-expected)>100){finish(false);notice="Scan stopped after manual tuning.";return;}
        if(a.highFreq<=a.lowFreq||expected<a.lowFreq||expected>a.highFreq){finish(true);notice="Check FFT view.";return;}
        int n=0;auto f=gui::waterfall.acquireLatestFFT(n);
        if(!f)return;
        vector<float> bins(f,f+n);gui::waterfall.releaseLatestFFT();
        if(n<16||!all_of(bins.begin(),bins.end(),[](float x){return isfinite(x);})){finish(true);return;}
        if(mode==Stitch)pano.add(bins.data(),n,a.lowFreq,a.highFreq);
        else{
            double delta=(a.highFreq-a.lowFreq)/n;
            int width=mode==AM?4000:80000;
            vector<float> inside;
            for(int i=0;i<n;i++){
                double df=abs(a.lowFreq+(i+.5)*delta-expected);
                if(df<=width&&(mode==AM||df>max(2000.,delta)))inside.push_back(bins[i]);
            }
            if(inside.empty()){finish(true);notice="Increase FFT resolution.";return;}
            sort(inside.begin(),inside.end());sort(bins.begin(),bins.end());
            float level=inside[mode==AM?inside.size()-1:inside.size()*3/4];
            float margin=level-bins[n/5];
            BroadcastReport r;
            if(auto b=link())r=b->read();
            if(abs(r.hz-expected)>100)r={};
            string id=safe(r.station.empty()?r.ps:r.station);
            int hz=int(expected);
            auto row=json{{"hz",hz},{"time",stamp()},{"grid",sigpath::iqFrontEnd.operatorLocation},
              {"db",level},{"margin",margin},{"candidate",margin>=threshold||r.sync||r.pi>=0},
              {"reference",known.count(hz)?known[hz]:""},{"id",id},{"pi",r.pi},{"sync",r.sync},{"audioMask",r.mask},{"mer",isfinite(r.mer)?r.mer:0},{"formats",r.formats}};
            results.push_back(row);
        }
        if(++index==int(plan.size()))finish(true);else advance();
    }
    void bookmarks(){
        json b=json::object();
        for(auto &r:results){
            if(!r.value("candidate",false))continue;
            int hz=r.at("hz");bool am=hz<2000000;
            string id=r.value("id","");if(id.find_first_not_of(' ')==string::npos)id=r.value("reference","");
            b[label(hz)+" MHz "+id]={{"frequency",hz},{"mode",am?2:1},{"bandwidth",am?10000:250000},{"vfo","Radio"}};
        }
        json data={{"bookmarks",b},{"showOnWaterfall",true}};
        string file="broadcast-bookmarks-"+stamp()+".json";
        ofstream o(root/file);o<<data.dump(2,' ',false,json::error_handler_t::replace);
        notice=o?file:"Bookmark export failed";
    }
    void propagation(){
        auto grid=sigpath::iqFrontEnd.operatorLocation;
        time_t now=time(nullptr);tm ut,local;gmtime_r(&now,&ut);localtime_r(&now,&local);
        ImGui::Text("%s  %02d:%02d local",grid.c_str(),local.tm_hour,local.tm_min);
        if(grid.size()<4||!isdigit((unsigned char)grid[2])||!isdigit((unsigned char)grid[3]))return;
        int a=toupper((unsigned char)grid[0])-'A',b=toupper((unsigned char)grid[1])-'A';
        if(a<0||a>17||b<0||b>17)return;
        double lon=20*a+2*(grid[2]-'0')-179;
        double rad=M_PI/180,lat=(10*b+(grid[3]-'0')-89.5)*rad;
        double dec=23.44*rad*sin(2*M_PI*(ut.tm_yday-80)/365.25);
        double angle=(15*(ut.tm_hour+ut.tm_min/60.-12)+lon)*rad;
        double elevation=asin(sin(lat)*sin(dec)+cos(lat)*cos(dec)*cos(angle))/rad;
        ImGui::Text("Sun ~%.0f deg, %s",elevation,elevation>5?"favor local":elevation< -5?"try distant AM":"twilight");
    }
    void draw(){
        if(!enabled)return;
        ImGui::PushID(this);
        if(mode!=Idle){
            ImGui::ProgressBar(float(index)/plan.size());
            ImGui::Text("%.3f MHz • step %d of %zu",expected/1e6,index+1,plan.size());
            if(ImGui::Button("Stop and return"))finish(true);
        }else{
            ImGui::TextWrapped("Scans retune Radio and interrupt listening. Use fixed gain and keep the FFT visible.");
            if(ImGui::Button("Scan FM"))start(FM);
            ImGui::SameLine();if(ImGui::Button("Scan FM + HD"))start(HD);
            ImGui::SliderInt("HD dwell",&dwell,5,30,"%d s");
            ImGui::SliderInt("Margin",&threshold,3,30,"%d dB");
            if(ImGui::TreeNode("Spectrum stitching")){
                ImGui::InputDouble("From MHz",&lo,0,0,"%.3f");
                ImGui::InputDouble("To MHz",&hi,0,0,"%.3f");
                if(ImGui::Button("Sweep"))start(Stitch);
                ImGui::TreePop();
            }
            if(ImGui::TreeNode("AM Explorer")){
                propagation();
                ImGui::TextWrapped("530-1700 kHz • 10 kHz steps. Use AM and an HF-capable source. Nighttime skywave can bring distant stations. Labels are candidates only.");
                if(ImGui::Button("Scan AM"))start(AM);
                for(auto &k:known)if(k.first<2000000){
                    auto title=to_string(k.first/1000)+" kHz  "+k.second;
                    if(ImGui::Button(title.c_str())&&mode==Idle)tune(k.first);
                }
                ImGui::TreePop();
            }
        }
        if(*max_element(pano.weight.begin(),pano.weight.end())>0){
            ImGui::PlotLines("##band",pano.data.data(),Panorama::N,0,"",-115,-20,{ImGui::GetContentRegionAvail().x,100});
            ImGui::Text("%.3f - %.3f MHz",pano.low/1e6,pano.high/1e6);
            if(ImGui::IsItemHovered())ImGui::SetTooltip("Full-resolution CSV in the Brown profile");
        }
        if(!notice.empty())ImGui::TextWrapped("%s",notice.c_str());
        if(!results.empty()){
            ImGui::Checkbox("Show weak channels",&all);
            if(mode==Idle&&ImGui::Button("Export bookmarks"))bookmarks();
            ImGui::BeginChild("DX log",{0,240},true);
            for(auto &r:results){
                if(!r.is_object()||!r.contains("hz")||!r["hz"].is_number())continue;
                if(!all&&!r.value("candidate",false))continue;
                int hz=r["hz"],pi=r.value("pi",-1);
                ImGui::PushID(hz);
                if(ImGui::Button(label(hz).c_str())&&mode==Idle)tune(hz);
                ImGui::SameLine();ImGui::Text("%.1f dB margin",r.value("margin",0.));
                ImGui::Text("%s  %s",r.value("time","").c_str(),r.value("grid","").c_str());
                if(!r.value("reference","").empty())ImGui::TextWrapped("Ref %s",r.value("reference","").c_str());
                if(r.value("sync",false))ImGui::Text("HD sync, MER %.1f dB",r.value("mer",0.));
                if(pi>=0)ImGui::Text("PI %04X",pi);
                if(pi>=0||r.value("sync",false))ImGui::TextWrapped("RX %s",r.value("id","").c_str());
                for(int i=0;i<8;i++)if(r.value("audioMask",0)&(1<<i)){
                    if(ImGui::SmallButton(("HD"+to_string(i+1)).c_str())&&mode==Idle){
                        tune(hz);if(auto b=link())b->select(i+1);
                    }
                    ImGui::SameLine();
                }
                if(r.value("audioMask",0))ImGui::NewLine();
                for(auto &old:previous)if(old.is_object()&&old.value("hz",0)==hz)
                    ImGui::Text("vs %s  %+.1f dB",old.value("grid","").c_str(),r.value("db",0.)-old.value("db",0.));
                ImGui::Separator();ImGui::PopID();
            }
            ImGui::EndChild();
        }
        ImGui::PopID();
    }
    ~Survey(){disable();gui::waterfall.onFFTRedraw.unbindHandler(&redraw);gui::menu.removeEntry(name);}
    void enable()override{enabled=true;}
    void disable()override{finish(true);enabled=false;}
    bool isEnabled()override{return enabled;}
    void postInit()override{}
};
}
MOD_EXPORT void _INIT_(){}
MOD_EXPORT ModuleManager::Instance *_CREATE_INSTANCE_(string n){return new Survey(n);}
MOD_EXPORT void _DELETE_INSTANCE_(ModuleManager::Instance*p){delete p;}
MOD_EXPORT void _END_(){}
