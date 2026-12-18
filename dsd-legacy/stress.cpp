#include "src/main.cpp"
#include <atomic>
#include <unistd.h>
#include <cassert>
int main(){
 alarm(40);
 auto lib=dlopen("./dsd_legacy.dylib",RTLD_NOW|RTLD_LOCAL);
 if(!lib)fprintf(stderr,"%s\n",dlerror());
 assert(lib&&dlsym(lib,"_CREATE_INSTANCE_"));
 unsigned seed=12345;
 for(int test=0;test<10;test++){
 auto in=std::make_unique<dsp::stream<dsp::complex_t>>();
 auto demod=std::make_unique<demod::OldDSD>();
 demod->init("Test",nullptr,in.get(),12500,48000);
 std::atomic<int> total{0};
 dsp::sink::Handler<dsp::stereo_t> sink(demod->getOutput(),[](dsp::stereo_t*,int n,void*p){*static_cast<std::atomic<int>*>(p)+=n;},&total);
 sink.start();demod->start();
 double phase=0;
 for(int block=0;block<480;block++){
 for(int j=0;j<1000;j++){
 seed=seed*1664525+1013904223;
 double f=(int)seed/2147483648.*3500;
 int idx=(block*1000+j)/10%504;
 if(test%2==1&&idx<24) f=DSTAR_SYNC[idx]=='1'?1200:-1200;
 phase+=f*2*M_PI/48000;
 in->writeBuf[j]={(float)cos(phase),(float)sin(phase)};
 }
 assert(in->swap(1000));}
 usleep(10000);
 demod->stop();sink.stop();
 fprintf(stderr,"Cycle %d: %d samples out\n",test+1,total.load());
 assert(total>0);
 }
 fprintf(stderr,"PASS 100 seconds of synthetic IQ, 10 start/stop cycles\n");_Exit(0);
}
