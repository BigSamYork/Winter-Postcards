#include "../NorthVillage/village31.hpp"
#include "../Village/village.hpp"
#include "../Wildlife/wildlife.hpp"
#include <cstdio>
using namespace winter;
struct Meter{
    float hi[2]{-99,-99},lo[2]{99,99},peak[2]{},sum[2]{};int n=0;
    void sample(float hip,float head){float h[]={hip,head};for(int k=0;k<2;k++){hi[k]=std::max(hi[k],h[k]);lo[k]=std::min(lo[k],h[k]);}}
    void stride(){for(int k=0;k<2;k++){float d=hi[k]-lo[k];sum[k]+=d;peak[k]=std::max(peak[k],d);hi[k]=-99;lo[k]=99;}++n;}
    void report(const char* label){std::printf("%s: %d intervals; hip/head mean %.1f/%.1f mm; worst %.1f/%.1f mm\n",
        label,n,1000*sum[0]/n,1000*sum[1]/n,1000*peak[0],1000*peak[1]);}
};
int main(){
    Scene s{Story::Gifts,11,0,43,{344,960,2.03f}};Meter road,residents,market;
    for(unsigned seed:{0u,31u,43u})for(int lane=0;lane<5;lane++){
        s.seed=seed;unsigned id=std::array<unsigned,5>{0,1,2,6,7}[lane];
        for(int i=0;i<60*48;i++){float t=i/60.f;auto a=town::roadWalker(s,id,lane,t,1);
            road.sample(a.pose.bones[0](town::joints[id][0]).y,a.pose.bones[2](town::joints[id][2]).y);
            if(i%60==59)road.stride();}
    }
    s={Story::Village,31,0,43,village31::camera};
    for(int k=0;k<2;k++)for(int i=0;i<26*60;i++){
        auto a=village31::detail::resident(s,k,i/60.f);
        residents.sample(a.pose.bones[0](town::joints[a.id][0]).y,a.pose.bones[2](town::joints[a.id][2]).y);
        if(i%60==59)residents.stride();
    }
    s={Story::Market,25,0,43,{355,990,1.60f}};
    for(int i=0;i<12*60;i++){
        s.time=i/60.;village_pose::FairRound round(s);
        auto a=village_pose::customer(s,s.cam.ground(693,478),round,0).d;auto& j=village_pose::bind(a.model);
        market.sample(a.pose.bones[0](j[0]).y,a.pose.bones[2](j[2]).y);
        if(i%60==59)market.stride();
    }
    road.report("Banff");residents.report("Lantern Village");market.report("Market");
    bool settled=road.peak[0]<.025f&&road.peak[1]<.025f&&residents.peak[1]<.030f&&market.peak[1]<.015f;
    for(int plate:{14,21}){
        s={Story::Owl,plate,0,43,{190,1020,2.14f},plate==21};float peak=0,previous=0;
        for(int i=0;i<=int((plate==21?fauna::townFlightSeconds:40)*60);i++){
            s.time=i/60.;std::vector<Draw> d;fauna::bird(s,d);float yaw=d.at(0).pose.yaw;
            if(i)peak=std::max(peak,std::abs(std::remainder(yaw-previous,2*pi))*60*180/pi);previous=yaw;
        }
        std::printf("Owl %d peak turn %.2f degrees/s\n",plate,peak);
        settled=settled&&peak>8&&peak<30;
    }
    return settled?0:1;
}
