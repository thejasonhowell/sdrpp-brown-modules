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
    assert(d.lines.front().find("Artist / Title")!=string::npos);
}
