#include "../../NorthVillage/village31.hpp"
#include "../village.hpp"
#include "../../Depot/performance.hpp"
#include "../../../GlacierElves/work.hpp"
#include <cstdio>
#include <cstring>
using namespace winter;
namespace vp=winter::village_pose;
struct Sample {
    V foot[2],hip,head,palm,root;
    float reach;
};
Sample read(const Draw& d,const Bind& j,int hand=0){
    auto at=[&](int b,V v){return vp::world(d,d.pose.bones[b](v));};
    int b=6+6*hand;
    V p=j[b+2]+unit(j[b+2]-j[b+1])*(d.group==Group::Workshop?.047f:.034f*j[2].y);
    if(d.group==Group::Village)p=village_art::grips[vp::bodyRig(d.model)-village_art::Clerk][hand];
    V shoulder=at(1,j[b]);
    return {{at(5,j[17]),at(11,j[18])},at(0,j[0]),at(2,j[2]),ry(-d.pose.yaw)(at(b+2,p)-shoulder),
            d.pose.world,len(j[b+1]-j[b])+len(p-j[b+1])};
}
Sample read(town::Rig r,int hand=0){std::vector<Draw> d;r.emit(d);return read(d[0],town::joints[r.id],hand);}
Sample take(int act,float t,unsigned seed){
    Scene s{Story::Gifts,11,t,seed,{344,960,2.03f}};
    if(act<5){
        unsigned id=std::array<unsigned,5>{0,1,5,8,6}[act];
        return read(town::roadWalker(s,id,act,t,1));
    }
    if(act==5){town::ParcelVisit visit(s);auto a=visit.body(0,t),b=visit.body(1,t);visit.hands(b,1,t,visit.parcels(a,b,t));return read(b);}
    if(act==6||act==7){s={Story::Village,31,t,seed,village31::camera};
        if(act==6)return read(village31::detail::resident(s,0,t));
        std::vector<Draw> d;village31::perform(s,d);return read(d[3],town::joints[d[3].model]);}
    if(act==8){s={Story::Market,25,t,seed,{355,990,1.60f}};vp::FairRound round(s);
        auto d=vp::customer(s,s.cam.ground(693,478),round,0).d;return read(d,vp::bind(d.model),1);}
    if(act==9){s={Story::Wreath,28,t,seed,{153,930,1.56f}};std::vector<Draw> draws;vp::doorScene(s,draws);
        for(auto& d:draws)if(d.model==village_art::TrailHanger)return read(d,vp::bind(d.model));}
    if(act==10||act==11){
        int who=act-10;
#ifdef GAIT145
        auto d=depot::crew(t,who,seed).d;
#else
        auto d=depot::crew(t,who).d;
#endif
        return read(d,depot::cast[who],who?1:0);}
    if(act==14){std::vector<Draw> d;float distance=vp::walkerSpeed*t;
#ifdef GAIT145
        vp::flatSled(d,{distance,0,0},distance,t,1,seed);
#else
        vp::flatSled(d,{distance,0,0},distance,t,1);
#endif
        return read(d.front(),vp::bind(d.front().model));}
    int who=act-12;std::array<workshop::Elf,2> crew;std::array<Bind,2> binds{depot::cast[0],depot::cast[1]};
#ifdef GAIT145
    workshop::poses(binds,t,crew,seed);
#else
    workshop::poses(binds,t,crew);
#endif
    Draw d;d.group=Group::Workshop;d.model=who;d.pose=crew[who].pose;
    return read(d,binds[who],who?1:0);
}
const char* names[]={"Banff cocoa child","Banff bells child","Banff lantern child","Banff short child","Banff courier","Parcel helper","North lantern adult","North parcel child","Market shopper","Wreath departure","Depot electrician","Depot jeweler","Glacier elf A","Glacier elf B","Tow adult"};
const float start[]={7,7,7,7,7,20,2,2,2,16.9f,22,25.6f,37,37,1};
const float duration[]={8,8,8,8,8,6,5,5,9,3.8f,3.1f,2.5f,13,13,8};
int main(){
    float longestChild=0,shortestAdult=99,longestElf=0;
    bool ok=true;puts("scene,seed,heel_strikes,median_same_sole_period_s,swing_apex_mm,arm_foreaft_range_pct_reach,hip_1s_range_mm,head_1s_range_mm,double_flight_frames,stance_creep_mm,deterministic_reseek");
    for(int act=0;act<15;act++)for(unsigned seed:{0u,31u,43u}){
        float apex=0,lo=9,hi=-9,hlo[2]{99,99},hhi[2]{-99,-99},bob[2]{},slip=0,lastTouch[2]{};
        int steps=0,flight=0;bool planted[2]{},repeat=true;V locked[2]{};
        std::vector<float> periods;
        int n=int(duration[act]*120);
        for(int i=0;i<=n;i++){
            float t=start[act]+i/120.f;auto a=take(act,t,seed);
            if(i%71==0){take(act,t+.133f,seed+7);auto b=take(act,t,seed);
                repeat&=len(a.foot[0]-b.foot[0])+len(a.foot[1]-b.foot[1])+len(a.palm-b.palm)==0;}
            for(int k=0;k<2;k++){
                auto p=a.foot[k];apex=std::max(apex,p.y);bool down=std::abs(p.y)<.000003f;
                if(down&&!planted[k]){
                    if(i){++steps;if(lastTouch[k]&&t-lastTouch[k]<1.8f)periods.push_back(t-lastTouch[k]);lastTouch[k]=t;}
                    locked[k]=p;
                }else if(down)slip=std::max(slip,len(p-locked[k]));
                planted[k]=down;
            }
            if(std::min(a.foot[0].y,a.foot[1].y)>.001f)++flight;
            lo=std::min(lo,a.palm.z/a.reach);hi=std::max(hi,a.palm.z/a.reach);
            for(int k=0;k<2;k++){float y=k?a.head.y:a.hip.y;
                hlo[k]=std::min(hlo[k],y);hhi[k]=std::max(hhi[k],y);
                if(i%120==119||i==n){bob[k]=std::max(bob[k],hhi[k]-hlo[k]);hlo[k]=99;hhi[k]=-99;}}
        }
        std::sort(periods.begin(),periods.end());
        std::printf("%s,%u,%d,%.4f,%.2f,%.2f,%.2f,%.2f,%d,%.4f,%s\n",names[act],seed,steps,
            periods.empty()?0:periods[periods.size()/2],1000*apex,100*(hi-lo),1000*bob[0],1000*bob[1],flight,1000*slip,repeat?"yes":"NO");
        ok&=repeat&&!flight;
#ifdef GAIT145
        ok&=steps>=4&&!periods.empty()&&slip<.00005f&&bob[1]<.030f;
        if(!periods.empty()){
            float cycle=periods[periods.size()/2];
            if(act<4||act==7)longestChild=std::max(longestChild,cycle);
            else if(act>=10&&act<14)longestElf=std::max(longestElf,cycle);
            else shortestAdult=std::min(shortestAdult,cycle);
        }
#endif
    }
#ifdef GAIT145
    ok&=std::max(longestChild,longestElf)+.09f<shortestAdult;
#endif
    return ok?0:1;
}
