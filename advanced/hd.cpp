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
        case NRSC5_EVENT_ID3:
            if(e->id3.program<8)d.song[e->id3.program]=string(e->id3.artist?e->id3.artist:"")+" / "+(e->id3.title?e->id3.title:"");
            break;
        case NRSC5_EVENT_AUDIO:
            if(d.accept(*e))d.player.write(e->audio.data,e->audio.count);
            break;
        }
    }
    void feed(complex<float> z){
        for(float v:{z.real(),z.imag()})bytes[pos++]=clamp(127.5f+127.f*v,0.f,255.f);
        if(pos==sizeof(bytes)){if(radio)nrsc5_pipe_samples_cu8(radio,bytes,pos);pos=0;}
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
    }
#endif
};
#ifndef TEST
#include "../shared/module.hpp"
#endif
