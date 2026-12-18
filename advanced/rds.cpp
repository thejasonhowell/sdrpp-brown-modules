#define MODULE_ID "rds_plus"
#define DESCRIPTION "FM broadcast • RDS / RadioText Plus. Reset when changing stations."
#define IQ_RATE 228000
#define IQ_BW 200000
#define MIN_RATE 240000
#define Decoder BrownRadioText
#define Receiver BrownRadioTextReceiver
#include "../shared/common.hpp"
#include <imgui.h>
#include <set>
struct Decoder:Output {
    struct Lane{
        complex<double> acc{},prev{};
        unsigned v=0;
        int state=0,wait=0,g[4]={};
    } lanes[12];
    int sample=0,pi=-1,ab=-1,oda=-1;
    string ps=string(8,' '),text=string(64,' '),title,artist;
    set<int> af;
    unsigned groups=0;
    static int crc(unsigned x){
        for(int i=25;i>=10;i--)if(x&(1u<<i))x^=0x5b9u<<(i-10);
        return x;
    }
    static void put(string&s,int i,int v){
        for(int j=0;j<2;j++){
            int c=(v>>(8-8*j))&255;
            s[i+j]=c>=32&&c<127?c:' ';
        }
    }
    void group(int a,int b,int c,int d){
        if(pi!=a){
            pi=a;ps.assign(8,' ');text.assign(64,' ');title.clear();artist.clear();af.clear();oda=-1;
        }
        int type=b>>11;
        if(type<=1){
            put(ps,2*(b&3),d);
            if(!type)for(int f:{c>>8,c&255})if(f>0&&f<=204)af.insert(875+f);
        }else if(type==4||type==5){
            if(ab!=(b&16)){ab=b&16;text.assign(64,' ');title.clear();artist.clear();}
            int i=(b&15)*(type==4?4:2);
            if(type==4)put(text,i,c);
            put(text,i+(type==4?2:0),d);
        }else if(type==6&&d==0x4BD7)oda=b&31;
        else if(type==oda){
            auto tag=[&](int code,int pos,int count){
                if(pos+count>64)return;
                if(code==1)title=text.substr(pos,count);
                if(code==4)artist=text.substr(pos,count);
            };
            if(b&8){
                tag(((b&7)<<3)|(c>>13),(c>>7)&63,1+((c>>1)&63));
                tag(((c&1)<<5)|(d>>11),(d>>5)&63,1+(d&31));
            }else{title.clear();artist.clear();}
        }
        status="Valid group receptions: "+to_string(++groups);
    }
    void feed(float x){
        complex<double> z=sample%2?complex<double>(0,sample%4==1?-x:x):complex<double>(sample%4?-x:x,0);
        for(int j=0;j<12;j++){
            Lane &l=lanes[j];
            int k=(sample+16*j)%192;
            l.acc+=(k<96?z:-z);
            if(k!=191)continue;
            l.v=((l.v<<1)|((l.acc*conj(l.prev)).real()<0))&0x3ffffff;
            l.prev=l.acc;l.acc={};
            if(l.wait&&--l.wait)continue;
            int rem=crc(l.v);
            static const int offsets[]={252,408,360,436};
            if(rem!=offsets[l.state]&&!(l.state==2&&rem==848)){l.state=0;continue;}
            l.g[l.state++]=l.v>>10;
            if(l.state==4){group(l.g[0],l.g[1],l.g[2],l.g[3]);l.state=0;}
            else l.wait=26;
        }
        sample=(sample+1)%192;
    }
    void ui(){
        if(pi<0)return;
        ImGui::Text("PI %04X   %s",pi,ps.c_str());
        ImGui::TextWrapped("%s",text.c_str());
        ImGui::TextWrapped("Artist %s\nTitle %s",artist.c_str(),title.c_str());
        string s;for(int f:af)s+=to_string(f/10)+"."+to_string(f%10)+" ";
        ImGui::TextWrapped("AF MHz  %s",s.c_str());
    }
};
#ifndef TEST
#include "../shared/module.hpp"
#endif
