#define TEST
#include "text.cpp"
#include <cassert>
int main(){
 Decoder d;
 double phase=0;
 auto send=[&](bool mark,int count){
  for(int i=0;i<count;i++){
   d.feed(.2*cos(phase));phase+=2*M_PI*(mark?2125:1955)/12000;
  }
 };
 send(true,500);
 for(int c:{20,1,18,18,24}){
  send(false,264);for(int j=0;j<5;j++)send(c&(1<<j),264);send(true,396);
 }
 assert(d.text=="HELLO");
 for(int mode:{1,2}){
  Decoder p;p.mode=mode;p.pitch=1500;
  int n=0,sgn=1;
  auto bit=[&](char b){
   if(b=='0')sgn=-sgn;
   for(int j=0;j<(mode==1?384:192);j++)p.feed(.1*sgn*cos(2*M_PI*1500*n++/12000.));
  };
  bit('1');
  for(char c:string("HELLO"))for(char b:string(psk_varicode_encode(c))+"00")bit(b);
  assert(p.text=="HELLO");
 }
}
