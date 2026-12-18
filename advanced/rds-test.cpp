#define TEST
#include "rds.cpp"
#include <cassert>
int main(){
 Decoder d;int sign=1;
 auto block=[&](unsigned v,int offset){
  unsigned data=(v<<10)|(Decoder::crc(v<<10)^offset);
  for(int b=25;b>=0;b--){
   if(data&(1<<b))sign=-sign;
   for(int j=0;j<192;j++)d.feed(sign*(j<96?1:-1)*cos(j*M_PI/2));
  }
 };
 for(int i=0;i<8;i++){
  block(0x1234,252);block(i%4,408);block(24,360);block(0x4142,436);
 }
 assert(d.pi==0x1234&&d.ps=="ABABABAB"&&d.af.count(899));
 d.group(0x1234,4<<11,0x534f,0x4e47);
 d.group(0x1234,(6<<11)|22,0,0x4bd7);
 d.group(0x1234,(22<<11)|8,(1<<13)|6,0);
 assert(d.title=="SONG");
}
