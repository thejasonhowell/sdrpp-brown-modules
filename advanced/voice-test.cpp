#define TEST
#include "voice.cpp"
#include <random>
int main(){
  Decoder d;
  std::mt19937 gen(7);
  for(int i=0;i<6;i++){
    d.mode=i%2;d.reset();
    for(int k=0;k<480000;k++)d.feed(int(gen()%2001-1000)*.0003f);
  }
}
