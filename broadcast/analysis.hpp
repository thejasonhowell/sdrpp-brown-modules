#pragma once
#include <algorithm>
#include <array>
#include <vector>
#include <cmath>
#include <complex>
#include <deque>
#include <string>
#include <numeric>
#include <cstdint>
using namespace std;
struct Panorama {
    static constexpr int N=4096;
    array<float,N> data,weight;
    double low=88e6,high=108e6;
    void clear(double l,double h){low=l;high=h;data.fill(-150);weight.fill(0);}
    Panorama(){clear(low,high);}
    void add(const float* samples,int n,double l,double h){
        if(n<16||h<=l)return;
        for(int i=0;i<N;i++){
            double x=(low+(high-low)*(i+.5)/N-l)/(h-l);
            if(x<.08||x>.92)continue;
            int k=min(n-1,int(x*n));
            float peak=samples[k];
            int radius=int((high-low)*n/(h-l)/N*.5);
            for(int j=max(0,k-radius);j<=min(n-1,k+radius);j++)peak=max(peak,samples[j]);
            if(!isfinite(peak))continue;
            float w=min(x-.08,.92-x);
            data[i]=(data[i]*weight[i]+peak*w)/(weight[i]+w);weight[i]+=w;
        }
    }
};
struct Envelope {
    deque<double> values;
    double power=0;
    int count=0;
    void feed(double v,int period){
        power+=v*v;
        if(++count==period){
            values.push_back(log(1e-12+power/period));
            if(values.size()>1000)values.pop_front();
            count=0;power=0;
        }
    }
};
inline pair<int,double> compareAudio(const deque<double>& a,const deque<double>& b){
    int n=min(a.size(),b.size()),delay=0;
    double score=0;
    if(n<300)return {0,0};
    for(int lag=-min(n-200,500);lag<=min(n-200,500);lag++){
        double x=0,y=0,xx=0,yy=0,xy=0;
        int m=n-abs(lag);
        for(int i=0;i<m;i++){
            double u=a[a.size()-n+i+max(0,-lag)],v=b[b.size()-n+i+max(0,lag)];
            x+=u;y+=v;xx+=u*u;yy+=v*v;xy+=u*v;
        }
        double r=(m*xy-x*y)/sqrt(max(1e-12,(m*xx-x*x)*(m*yy-y*y)));
        if(r>score){score=r;delay=lag*20;}
    }
    return {delay,score};
}
struct Multiplex {
    array<float,2048> samples{};
    array<float,512> db{};
    int used=0,cooldown=0;
    void feed(float v){
        if(cooldown){--cooldown;return;}
        samples[used++]=v;
        if(used!=2048)return;
        used=0;cooldown=55000;
        array<complex<float>,2048> a{};
        for(int i=0,j=0;i<2048;i++){
            a[j]=samples[i]*float(.5-.5*cos(2*M_PI*i/2048));
            int b=1024;while(b&&(j&b)){j^=b;b>>=1;}j|=b;
        }
        for(int m=2;m<=2048;m*=2){
            auto w=polar(1.f,float(-2*M_PI/m));
            for(int k=0;k<2048;k+=m){
                complex<float> t=1;
                for(int j=0;j<m/2;j++,t*=w){
                    auto u=a[k+j],v=t*a[k+j+m/2];a[k+j]=u+v;a[k+j+m/2]=u-v;
                }
            }
        }
        for(int j=0;j<512;j++)db[j]=10*log10f(1e-12f+max(norm(a[j*2]),norm(a[j*2+1]))/262144.f);
    }
};
