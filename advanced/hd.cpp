#define MODULE_ID "hd_radio"
#define DESCRIPTION "Tune to the FM station center. Use 2.4 MS/s or higher. Green indicates decoded audio."
#define COMPLEX_INPUT
#define HD_PANEL
#define IQ_RATE 1488375
#define IQ_BW 600000
#define MIN_RATE 1500000
#define Decoder BrownHDDecoder
#define Receiver BrownHDReceiver
#include "../shared/common.hpp"
#include <chrono>
#include <mutex>
#include <imgui.h>
#ifndef TEST
#include <signal_path/signal_path.h>
#endif
extern "C" {
#include <nrsc5.h>
}
#include "player.hpp"
#include "rds-core.hpp"
#include "../broadcast/feed.hpp"
#include "../broadcast/analysis.hpp"
#include "../broadcast/art.hpp"
struct Decoder: Output {
    using Clock=chrono::steady_clock;
    nrsc5_t* radio=nullptr;
    unsigned char bytes[16384];
    int pos=0,program=1;
    bool play=false,locked=false,ducked=false;
    mutex state;
    array<Clock::time_point,8> heard{};
    array<unsigned,8> errors{};
    array<string,8> song{};
    string station;
    HDPlayer player;
    Multiplex scope;
    BrownRadioText rds;
    Album art;
    Envelope analog,digital;
    complex<float> sum{},previous{};
    int phase=0,bin=0;
    double lowpass=0,mer=0;
    array<string,8> formats{};
    string delay;
    BroadcastReport report(double hz){
        lock_guard<mutex> g(state);
        BroadcastReport r{hz,station,rds.ps,rds.pi,0,locked,mer,formats};
        for(int i=0;i<8;i++)if(active(i))r.mask|=1<<i;
        return r;
    }
    void multiplex(){
        lock_guard<mutex> g(state);
        for(int i=0;i<pos;i+=2){
            sum+=complex<float>(bytes[i]-127.5f,bytes[i+1]-127.5f);
            phase+=228000;
            if(phase<1488375)continue;
            phase-=1488375;
            float m=arg(sum*conj(previous));previous=sum;sum={};
            rds.feed(m);scope.feed(m);
            lowpass+=m;
            if(++bin==19){analog.feed(lowpass/19,240);bin=0;lowpass=0;}
        }
    }
    Decoder(){init();}
    void init(){
        if(nrsc5_open_pipe(&radio))radio=nullptr;
        else nrsc5_set_callback(radio,receive,this);
    }
    void route(){
#ifndef TEST
        auto &streams=sigpath::sinkManager.streams;
        auto it=streams.find("Radio");
        if(it!=streams.end()&&it->second&&(play||ducked)){
            auto s=it->second;
            // Change DSP gain only. Keep the stored slider and mute preference intact.
            s->volumeAjust.setVolume(play?0.0:s->getVolume());
        }
#endif
        ducked=play;
    }
    void select(int p,bool enabled){
        if(program!=p || play!=enabled)player.stop();
        program=p;play=enabled;route();
    }
    void silence(){select(program,false);}
    ~Decoder(){silence();if(radio)nrsc5_close(radio);}
    void retune(){
        if(radio)nrsc5_close(radio);
        radio=nullptr;pos=0;locked=false;heard={};errors={};song={};
        station.clear();player.stop();init();
        scope={};rds=BrownRadioText{};art.reset();analog={};digital={};sum=previous={};
        phase=bin=0;lowpass=mer=0;formats={};delay.clear();
    }
    bool active(int idx) const {
        return locked && heard[idx]!=Clock::time_point{} &&
               Clock::now()-heard[idx]<chrono::seconds(3);
    }
    bool accept(const nrsc5_event_t&e){
        auto i=e.audio.program;
        if(i>=8)return false;
        if(e.audio.flags&NRSC5_AUDIO_FLAGS_DECODING_ERROR)++errors[i];
        if(!locked||e.audio.flags||!e.audio.data||!e.audio.count)return false;
        heard[i]=Clock::now();
        return play&&program==int(i)+1;
    }
    static void receive(const nrsc5_event_t*e,void*ctx){
        auto &d=*(Decoder*)ctx;
        lock_guard<mutex> g(d.state);
        switch(e->event){
        case NRSC5_EVENT_SYNC:d.locked=true;break;
        case NRSC5_EVENT_LOST_SYNC:
            d.locked=false;d.heard={};d.player.stop();break;
        case NRSC5_EVENT_STATION_NAME:if(e->station_name.name)d.station=e->station_name.name;break;
        case NRSC5_EVENT_MER:d.mer=(e->mer.lower+e->mer.upper)*.5;break;
        case NRSC5_EVENT_AUDIO_SERVICE:{
            const char *name=nullptr;
            nrsc5_program_type_name(e->audio_service.type,&name);
            if(name&&e->audio_service.program<8)d.formats[e->audio_service.program]=name;
            break;
        }
        case NRSC5_EVENT_LOT:
            if(e->lot.mime==NRSC5_MIME_JPEG||e->lot.mime==NRSC5_MIME_PNG)
                d.art.store(e->lot.lot,e->lot.data,e->lot.size);
            break;
        case NRSC5_EVENT_ID3:
            if(e->id3.program<8)d.art.lot[e->id3.program]=e->id3.xhdr.lot;
            if(e->id3.program<8)d.song[e->id3.program]=string(e->id3.artist?e->id3.artist:"")+" / "+(e->id3.title?e->id3.title:"");
            break;
        case NRSC5_EVENT_AUDIO:
            if(!e->audio.program&&e->audio.data&&!e->audio.flags)
                for(size_t i=1;i<e->audio.count;i+=2)
                    d.digital.feed((e->audio.data[i-1]+e->audio.data[i])/65536.,882);
            if(d.accept(*e))d.player.write(e->audio.data,e->audio.count);
            break;
        }
    }
    void feed(complex<float> z){
        for(float v:{z.real(),z.imag()})bytes[pos++]=clamp(127.5f+127.f*v,0.f,255.f);
        if(pos==sizeof(bytes)){multiplex();if(radio)nrsc5_pipe_samples_cu8(radio,bytes,pos);pos=0;}
    }
#ifndef TEST
    void panel(bool running){
        // Only contend with event updates, never the multi-megasample IQ loop.
        lock_guard<mutex> g(state);
        ImGui::TextUnformatted(!running?"Stopped":!radio?"Decoder unavailable":locked?"Digital sync":"Searching for digital sync");
        ImGui::BeginDisabled(!running||!radio);
        float width=max(32.f,(ImGui::GetContentRegionAvail().x-3*ImGui::GetStyle().ItemSpacing.x)/4);
        for(int i=0;i<8;i++){
            if(i%4)ImGui::SameLine();
            string label="HD"+to_string(i+1);
            ImGui::PushStyleColor(ImGuiCol_Button,active(i)?IM_COL32(12,111,79,255):IM_COL32(54,63,78,255));
            if(ImGui::Button(label.c_str(),{width,0}))select(i+1,true);
            ImGui::PopStyleColor();
        }
        bool enabled=play;
        if(ImGui::Checkbox("HD only (Mac output)",&enabled))select(program,enabled);
        ImGui::EndDisabled();
        ImGui::Text("HD%d  |  %s  |  Errors %u",program,!play?"Off":active(program-1)?"Playing":"Waiting",errors[program-1]);
        ImGui::BeginChild("HD details",{0,85},true);
        if(!play)ImGui::TextWrapped("Select HD1–HD8 to replace Radio audio.");
        else if(!active(program-1))ImGui::TextWrapped("No digital audio for HD%d. Radio is silenced.",program);
        ImGui::TextWrapped("%s",station.c_str());
        ImGui::TextWrapped("%s",song[program-1].c_str());
        ImGui::EndChild();
        art.draw(program-1);
        if(ImGui::TreeNode("HD Explorer")){
            ImGui::Text("Mean sideband MER %.1f dB",mer);
            for(int i=0;i<8;i++)if(active(i)||!formats[i].empty()||!song[i].empty())
                ImGui::TextWrapped("HD%d %s %s %s",i+1,active(i)?"audio":"",formats[i].c_str(),song[i].c_str());
            ImGui::TreePop();
        }
        if(ImGui::TreeNode("FM multiplex")){
            ImGui::PlotLines("##mpx",scope.db.data(),512,0,"0 - 114 kHz",-90,0,{ImGui::GetContentRegionAvail().x,105});
            ImGui::TextWrapped("0-15 L+R   19 pilot   23-53 L-R   57 RDS   67/92 SCA (kHz)");
            for(int f:{19,38,57,67,92}){
                int i=round(f*512./114);
                ImGui::Text("%d kHz   %.1f dB",f,*max_element(scope.db.begin()+i-2,scope.db.begin()+i+3));
            }
            rds.ui();ImGui::TreePop();
        }
        if(ImGui::TreeNode("Analog vs HD1")){
            if(ImGui::Button("Analog"))select(1,false);
            ImGui::SameLine();if(ImGui::Button("Digital"))select(1,true);
            if(ImGui::Button("Estimate delay")){
                auto [ms,c]=compareAudio(analog.values,digital.values);
                delay=c<.45?"Insufficient match. Try after 20 s.":"HD1 relative to FM: "+to_string(ms)+" ms, match "+to_string(int(100*c))+"%";
            }
            ImGui::TextWrapped("%s",delay.c_str());ImGui::TreePop();
        }
    }
#endif
};
#ifndef TEST
#include "../shared/module.hpp"
#endif
