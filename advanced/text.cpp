#define MODULE_ID "text_modes"
#define DESCRIPTION "USB audio • tune RTTY mark or PSK carrier to pitch. Use narrow filters."
#define AUDIO
#define Decoder BrownTextModes
#define Receiver BrownTextReceiver
#include "../shared/common.hpp"
#include <imgui.h>
#include <pskvaricode.h>
struct Decoder:Output {
    int mode=0,pitch=2125,shift=170,rate=0;
    bool reverse=false,fig=false,prev=true;
    int n=0,timer=-1,bit=0,code=0;
    float window[288]={};
    complex<double> sum{},old{};
    int phase=0;
    unsigned word=0;
    string text;
    void emit(char c){
        if(c=='\r'||c=='\n'){event(text);text.clear();}
        else if(c>=32&&c<127)text+=c;
        if(text.size()>=72){event(text);text.clear();}
    }
    void tty(bool mark){
        int unit=rate==0?264:rate==1?240:160;
        if(timer<0){
            if(prev&&!mark){timer=unit+unit/2;bit=code=0;}
        }else if(--timer==0){
            if(bit<5){code|=int(mark)<<bit++;timer=unit;}
            else{
                if(mark){
                    static const char letters[]="\0E\nA SIU\rDRJNFCKTZLWHYPQOBG\0MXV\0";
                    static const char figures[]="\0003\n- '87\r$4\a,!:(5\042)2#6019?&\0./;\0";
                    if(code==27||code==31)fig=code==27;
                    else emit((fig?figures:letters)[code]);
                }
                timer=-1;
            }
        }
        prev=mark;
    }
    void feed(float v){
        if(mode==0){
            window[n%144]=window[144+n%144]=v; ++n;
            if(n>=144&&n%8==0){
                auto power=[&](int f){return energy(window+n%144,144,f);};
                bool mark=(power(pitch)>power(pitch-shift))!=reverse;
                for(int j=0;j<8;j++)tty(mark);
                if(n>=144000)n=144;
            }
        }else{
            int k=n++%12000;
            if(n==12000)n=0;
            sum+=polar(1.,-2*M_PI*pitch*k/12000.)*double(v);
            int unit=mode==1?384:192;
            if(++phase>=unit){
                if(norm(old)>1e-7 && norm(sum)>1e-7){
                    word=(word<<1)|((sum*conj(old)).real()>0);
                    if((word&3)==0){
                        int c=psk_varicode_decode(word>>2);
                        if(c>0&&c<128)emit(c);
                        word=0;
                    }
                }
                old=sum;sum={};phase=0;
            }
        }
    }
    void ui(){
        if(ImGui::Combo("Mode",&mode,"RTTY\0BPSK31\0BPSK63\0")){
            n=phase=word=0;sum=old={};timer=-1;prev=true;fig=false;
            pitch=mode?1500:2125;
        }
        ImGui::SliderInt("Pitch Hz",&pitch,400,3000);
        if(!mode){
            ImGui::SliderInt("Shift",&shift,85,350);
            ImGui::Combo("Baud",&rate,"45.45\0 50\0 75\0");
            ImGui::Checkbox("Reverse",&reverse);
        }else if(ImGui::Button("Shift timing 1/4 bit"))phase=(phase+(mode==1?96:48))%(mode==1?384:192);
        ImGui::TextWrapped("%s",text.c_str());
    }
};
#ifndef TEST
#include "../shared/module.hpp"
#endif
