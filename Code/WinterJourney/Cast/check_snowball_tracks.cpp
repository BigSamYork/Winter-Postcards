#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include "../Tracks/snowball.hpp"
#include <chrono>
#include <iostream>

int main(){
    using namespace winter;
    using namespace snow_tracks;
    using namespace town::snow_game;
    int peak=0,active=0,empty=0;uint64_t total=0;double us=0;
    struct Court {Patch patch;Camera lens;};
    for(auto c:{Court{meadow,{245,1030,1.96f}},Court{cameos[0],{275,1020,2.2f}},
                 Court{cameos[1],{235,960,2.27f}},Court{cameos[2],{190,1020,2.14f}},Court{brick,{375,930,1.85f}}}){
        int catchHands[2][2]{},one=0,either=0,steps=0;double sx=0,sy=0,xx=0,yy=0,xy=0;
        for(unsigned seed=0;seed<256;seed++){
            Scene s{c.patch.story,c.patch.plate,0,seed,c.lens};
            for(double t:{-.2,0.,.0004,.25,3.8,5.51,13.334,8640000.875}){
                s.time=t+(c.patch.plate==31?yardStart:0.f);bool visible=activeCourt(s)&&t>0;
                auto start=std::chrono::steady_clock::now(),end=start;
                auto b=snowballBatch(s);end=std::chrono::steady_clock::now();
                if(visible){us+=std::chrono::duration<double,std::micro>(end-start).count();++active;}
                else if(b.count!=0){std::cerr<<"Contact when court not visible\n";return 1;}
                else ++empty;
                peak=std::max(peak,int(b.count));total+=int(b.count);
                if(t>3){
                    auto q=s;q.seed^=92614;q.time=.21;snowballBatch(q);
                    auto replay=snowballBatch(s);
                    if(std::memcmp(&b,&replay,sizeof(b))){std::cerr<<"Seek changed history\n";return 1;}
                }
            }
            double entry=c.patch.plate==31?yardStart:0.;
            s.time=entry;if(!activeCourt(s))continue;
            auto g=pitch(s,c.patch);double begin=entry+offset(s);
            for(int n=int(std::floor(begin/exchange));n*exchange<begin+15;n++){
                Rally a(g,n);auto b=a.b;double at=n*double(exchange)+b.release+b.toMark;
                if(b.caught&&at>=begin+(g.yard?0.:3.25)&&at<begin+14.9){
                    std::vector<Draw> d;draw(g,at+.0001,d);
                    auto tip=a.player(1-b.who,b.release+b.toMark+.0001f).tip[b.receive];
                    if(d.size()!=3||d.back().model!=9||len(d.back().pose.world-tip)>.0003f*g.size)return 1;
                    ++catchHands[1-b.who][b.receive];
                }
                for(int i=1;i<=90;i++){
                    float t=i*.05f;double chapter=n*double(exchange)+t-begin;
                    if(chapter<(g.yard?.1:3.25)||chapter>=14.9)continue;
                    auto vel=[&](int k){return (a.path(k,t).p-a.path(k,t-.05f).p)*(20/g.size);};
                    V x=vel(0),y=vel(1);bool mx=len(x)>.32f,my=len(y)>.32f;
                    one+=mx!=my;either+=mx||my;sx+=x.x;sy+=y.x;xx+=x.x*x.x;yy+=y.x*y.x;xy+=x.x*y.x;++steps;
                }
            }
        }
        double corr=(xy-sx*sy/steps)/std::sqrt((xx-sx*sx/steps)*(yy-sy*sy/steps)),solo=double(one)/either;
        std::cout<<"plate "<<c.patch.plate<<" visible-window actual caught balls child0 L/R "<<catchHands[0][0]<<"/"<<catchHands[0][1]
                 <<", child1 "<<catchHands[1][0]<<"/"<<catchHands[1][1]<<"; root velocity r "<<corr
                 <<", one/either moving "<<solo<<" ("<<steps<<" sampled intervals)\n";
        if(!catchHands[0][0]||!catchHands[0][1]||!catchHands[1][0]||!catchHands[1][1]||std::abs(corr)>.55||solo<.35)return 1;
    }
    std::cout<<active<<" active, "<<empty<<" empty samples from 1280 host/seed combinations; "<<total
        <<" solved strikes, capacity high water "<<peak<<"/64; replay bit-exact incl. 100-day seeks. Measured reconstruct CPU "
        <<us/active<<" us/active sample including startup; not whole-frame GPU time.\n";
    return peak>0&&peak<64?0:1;
}
