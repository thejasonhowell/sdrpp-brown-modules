#include "analysis.hpp"
#include <cassert>
#include <random>
int main(){
    Panorama p;
    p.clear(0,16);
    vector<float> a(200,-70),b(200,-60);
    p.add(a.data(),200,-1,10);p.add(b.data(),200,6,17);
    assert(p.data.front()==-70&&p.data.back()==-60);
    assert(abs(p.data[2048]+65)<.1);
    for(auto x:p.weight)assert(x>0);
    Multiplex m;
    for(int i=0;i<2048;i++)m.feed(sin(i*2*M_PI*19000/228000));
    assert(max_element(m.db.begin(),m.db.end())-m.db.begin()==85);
    mt19937 gen(1);deque<double> x,y;
    for(int i=0;i<800;i++){x.push_back(gen()%50);y.push_back(i<37?0:x[i-37]);}
    assert(compareAudio(x,y).first==740&&compareAudio(y,x).first==-740);
    assert(compareAudio({},{}).second==0);
}
