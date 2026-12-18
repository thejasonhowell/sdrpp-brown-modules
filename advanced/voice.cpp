#define MODULE_ID "voice_monitor"
#define DESCRIPTION "48 kHz discriminator • DMR / D-STAR / NXDN / YSF. For P25 Phase I use Radio > DSD Legacy. Mute raw Radio noise separately."
#define IQ_RATE 48000
#define IQ_BW 12500
#define MIN_RATE 48000
#define Decoder BrownVoiceDecoder
#define Receiver BrownVoiceReceiver
#include "../shared/common.hpp"
#include <dsd_decoder.h>
#include <imgui.h>
#include <AudioToolbox/AudioToolbox.h>
#include <atomic>
#include <memory>
struct VoicePlayer {
    AudioQueueRef q=nullptr;
    atomic<int> queued{0};
    static void done(void *p,AudioQueueRef q,AudioQueueBufferRef b){
        AudioQueueFreeBuffer(q,b);
        --static_cast<VoicePlayer*>(p)->queued;
    }
    void write(short* pcm,int n){
        if(!pcm||n<=0||n>8000||queued>=12)return;
        if(!q){
            AudioStreamBasicDescription a={8000,kAudioFormatLinearPCM,kLinearPCMFormatFlagIsSignedInteger|kLinearPCMFormatFlagIsPacked,2,1,2,1,16,0};
            if(AudioQueueNewOutput(&a,done,this,nullptr,nullptr,0,&q))return;
            AudioQueueSetParameter(q,kAudioQueueParam_Volume,.35);
        }
        AudioQueueBufferRef b;
        if(AudioQueueAllocateBuffer(q,n*2,&b))return;
        memcpy(b->mAudioData,pcm,n*2);
        b->mAudioDataByteSize=n*2;
        ++queued;
        if(AudioQueueEnqueueBuffer(q,b,0,nullptr)){--queued;AudioQueueFreeBuffer(q,b);}
        else AudioQueueStart(q,nullptr);
    }
    ~VoicePlayer(){if(q)AudioQueueDispose(q,true);}
};
struct Decoder: Output {
    using D=DSDcc::DSDDecoder;
    unique_ptr<D> d;
    VoicePlayer player;
    int mode=0,slot=0,n=0;
    bool listen=false;
    string last;
    char search[48]={};
    deque<string> history;
    Decoder(){reset();}
    void reset(){
        d=make_unique<D>();d->setQuiet();d->setStereo(false);d->enableMbelib(true);
        d->setDataRate(mode?D::DSDRate2400:D::DSDRate4800);
        d->setDecodeMode(D::DSDDecodeAuto,true);d->muteEncryptedP25(true);
        last.clear();status="Waiting for sync";
    }
    void feed(float x){
        d->run(short(clamp(x*14500.f,-32000.f,32000.f)));
        if(++n%480)return;
        int a=0,b=0;auto p=d->getAudio1(a);auto q=d->getAudio2(b);
        if(listen)player.write(slot?q:p,slot?b:a);
        d->resetAudio1();d->resetAudio2();
        if(n<4800)return;
        n=0;
        int s=d->getSyncType();
        string text;
        if(s==6||s==7||s==18||s==19){
            auto& r=d->getDStarDecoder();text="D-STAR "+r.getMySign()+" > "+r.getYourSign();
        }else if(s==8||s==9||s==16||s==17){
            auto&r=d->getNXDNDecoder();text="NXDN RAN "+to_string(r.getRAN())+" "+to_string(r.getSourceId())+" > "+to_string(r.getDestinationId());
        }else if(s>=10&&s<=13){
            auto&r=d->getDMRDecoder();text="DMR CC "+to_string(r.getColorCode())+" S1 "+string(r.getSlot0Text(),26)+" S2 "+string(r.getSlot1Text(),26);
        }else if(s==D::DSDSyncYSF){
            auto&r=d->getYSFDecoder();text="Fusion "+string(r.getSrc(),10)+" > "+string(r.getDest(),10)+" FICH "+to_string(int(r.getFICHError()));
        }else if(s==0||s==1)text="P25 sync • use DSD Legacy";
        for(char &c:text)if(c<32||c>126)c=' ';
        status=text.empty()?"Waiting for sync":text;
        if(text!=last&&!text.empty()){
            event(text);history.push_front(lines.front());if(history.size()>250)history.pop_back();
            lines.clear();
        }
        last=text;
    }
    void ui(){
        if(ImGui::Combo("Symbols",&mode,"Auto 4800\0NXDN 2400\0"))reset();
        ImGui::Text("Symbol sync quality %d",d->getSymbolSyncQuality());
        ImGui::Checkbox("Voice to Mac output",&listen);
        ImGui::Combo("Voice",&slot,"Primary / slot 1\0Slot 2\0");
        ImGui::InputText("Find",search,sizeof search);
        ImGui::BeginChild("VoiceHistory",{0,150},true);
        for(auto&s:history)if(s.find(search)!=string::npos)ImGui::TextWrapped("%s",s.c_str());
        ImGui::EndChild();
    }
};
#ifndef TEST
#include "../shared/module.hpp"
#endif
