#define MODULE_ID "hd_radio"
#define DESCRIPTION "FM HD Radio • tune to the station center. Use 2.4 MS/s or higher. Audio is opt-in."
#define COMPLEX_INPUT
#define IQ_RATE 1488375
#define IQ_BW 600000
#define MIN_RATE 1500000
#define Decoder BrownHDDecoder
#define Receiver BrownHDReceiver
#include "../shared/common.hpp"
#include <imgui.h>
extern "C" {
#include <nrsc5.h>
}
#include "player.hpp"
struct Decoder: Output {
    nrsc5_t* radio=nullptr;
    int program=1;
    unsigned char bytes[16384];
    int pos=0,errors=0;
    bool play=false;
    HDPlayer player;
    Decoder(){
        if(nrsc5_open_pipe(&radio))status="NRSC5 initialization failed";
        else nrsc5_set_callback(radio,receive,this);
    }
    ~Decoder(){if(radio)nrsc5_close(radio);}
    static void receive(const nrsc5_event_t*e,void*ctx){
        auto &d=*(Decoder*)ctx;
        switch(e->event){
        case NRSC5_EVENT_SYNC:d.status="Digital sync";break;
        case NRSC5_EVENT_LOST_SYNC:d.status="Sync lost";break;
        case NRSC5_EVENT_STATION_NAME:if(e->station_name.name)d.event(e->station_name.name);break;
        case NRSC5_EVENT_ID3:
            d.event("HD"+to_string(e->id3.program+1)+" "+(e->id3.artist?e->id3.artist:"")+" / "+(e->id3.title?e->id3.title:""));break;
        case NRSC5_EVENT_AUDIO:
            if(e->audio.program+1!=d.program)break;
            if(e->audio.flags&NRSC5_AUDIO_FLAGS_DECODING_ERROR)++d.errors;
            else if(d.play)d.player.write(e->audio.data,e->audio.count);
            break;
        }
    }
    void feed(complex<float> z){
        for(float v:{z.real(),z.imag()})bytes[pos++]=clamp(127.5f+127.f*v,0.f,255.f);
        if(pos==sizeof(bytes)){if(radio)nrsc5_pipe_samples_cu8(radio,bytes,pos);pos=0;}
    }
    void ui(){
        ImGui::SliderInt("Program",&program,1,8);
        ImGui::Checkbox("Audio to Mac",&play);
        ImGui::Text("Audio errors %d",errors);
    }
};
#ifndef TEST
#include "../shared/module.hpp"
#endif
