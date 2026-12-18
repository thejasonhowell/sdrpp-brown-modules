#define TEST
#include "hd.cpp"
#include <cassert>
int main(){
    Decoder d;
    assert(d.radio);
    for(int i=0;i<1488375;i++)d.feed({0,0});
    nrsc5_event_t e{};
    e.event=NRSC5_EVENT_ID3;
    e.id3.artist="Artist";
    e.id3.title="Title";
    Decoder::receive(&e,&d);
    assert(d.song[0]=="Artist / Title");
    short samples[4096]={};
    e={}; e.event=NRSC5_EVENT_SYNC;
    Decoder::receive(&e,&d);
    e={}; e.event=NRSC5_EVENT_AUDIO;
    e.audio.data=samples;e.audio.count=4096;
    for(int selection=1;selection<=8;selection++){
        d.select(selection,true);
        for(int channel=0;channel<8;channel++){
            e.audio.program=channel;
            assert(d.accept(e)==(selection==channel+1));
            assert(d.active(channel));
        }
        e.audio.program=selection-1;
        e.audio.flags=NRSC5_AUDIO_FLAGS_UNAVAILABLE;
        assert(!d.accept(e));
        e.audio.flags=NRSC5_AUDIO_FLAGS_DECODING_ERROR;
        assert(!d.accept(e));
        e.audio.flags=0;
        d.silence();
        assert(!d.accept(e));
    }
    d.select(2,true);
    e.event=NRSC5_EVENT_LOST_SYNC;
    Decoder::receive(&e,&d);
    assert(!d.active(1));
    d.retune();
    assert(d.song[0].empty()&&!d.locked);
}
