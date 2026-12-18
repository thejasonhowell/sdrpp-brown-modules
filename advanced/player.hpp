#pragma once
#include <AudioToolbox/AudioToolbox.h>
#include <atomic>
#include <memory>
struct HDPlayer {
    AudioQueueRef q=nullptr;
    atomic<int> queued{0};
    static void done(void *p,AudioQueueRef q,AudioQueueBufferRef b){
        AudioQueueFreeBuffer(q,b);
        --static_cast<HDPlayer*>(p)->queued;
    }
    void write(const short* pcm,int n){
        if(!pcm||n<=0||n>8000||queued>=12)return;
        if(!q){
            AudioStreamBasicDescription a={44100,kAudioFormatLinearPCM,kLinearPCMFormatFlagIsSignedInteger|kLinearPCMFormatFlagIsPacked,4,1,4,2,16,0};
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
    void stop(){
        if(q)AudioQueueDispose(q,true);
        q=nullptr;
        queued=0;
    }
    ~HDPlayer(){stop();}
};
