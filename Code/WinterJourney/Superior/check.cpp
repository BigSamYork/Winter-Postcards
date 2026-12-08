#include "shore.hpp"
#include <fstream>
#include <iostream>
#include <iomanip>
using namespace winter;
namespace sh=superior;
void must(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char** argv){try{
    auto alpha=std::ifstream(argc>1?argv[1]:"Proof\\water.bytes",std::ios::binary);
    std::vector<char> water(1280*600);
    must(bool(alpha.read(water.data(),water.size())),"run prepare_proof.py first");
    float separation=100,minimum=100,maximum=-100,longest=0,clearance=100,low=100,lift=0,reach=0,speedMax=0;
    float travel=0;unsigned worstSeed=0;int worstSkater=0;double worstTime=0;
    int shots=0,feet=0,looks[3]{},with=0,without=0;
    for(unsigned seed:{0u,1u,2u,3u,5u,19u,78u,193u,1313u,3719u,4093u}){
        std::array<int,4> count{};std::array<V,4> last{},start{};
        bool claudia=sh::model(0,seed)==town::Claudia;
        if(claudia){
            std::vector<Draw> ds;sh::perform({static_cast<Story>(22),20,1,seed,sh::camera},ds,30);town::dressClaudia(seed,ds);
            unsigned look=ds.back().model==28?1:ds.back().model==29?2:0;looks[look]++;with++;
        }else without++;
        for(int frame=0;frame<=24*120;++frame){
            double t=frame/24.;V worlds[4];
            for(int i=0;i<4;i++){
                auto d=sh::body(i,t,seed);auto blades=sh::runners(d);
                auto motion=sh::track(i,t,seed);
                auto& j=town::joints[d.model];
                unsigned ri=blades.model-19;float heights[2];
                V centres[2];
                for(int k=0;k<2;k++){
                    V sole=town::joints[ri][17+k];auto& f=blades.pose.bones[5+6*k];
                    V bladeCenter=f(sole+V{0,-.038f,.017f});
                    centres[k]=blades.pose.world+ry(blades.pose.yaw)(bladeCenter*blades.scale);
                    heights[k]=centres[k].y;auto mark=sh::camera.project(centres[k]);int x=int(mark.x),y=int(mark.y);
                    must(x>=4&&x<1276&&y>359&&y<597,"blade left photo");
                    must(uint8_t(water[1280*y+x])==255,"actual blade on shore");
                    for(int dx:{-4,4})for(int dy:{-2,2})
                        must(uint8_t(water[(y+dy)*1280+x+dx])>248,"blade edge touches rock");
                    feet++;
                }
                float grounded=std::min(heights[0],heights[1]);
                if(motion.air==0){minimum=std::min(minimum,grounded);
                    if(grounded>maximum){maximum=grounded;worstSeed=seed;worstSkater=i;worstTime=t;}}
                V pelvis=d.pose.bones[0]((j[3]+j[9])*.5f);
                if(motion.duck>.999f){
                    auto free=d.pose.bones[11](j[18]);auto sty=d.pose.bones[5](j[17]);float h=j[2].y;
                    low=std::min(low,pelvis.y/h);lift=std::max(lift,(free.y-sty.y)/h);reach=std::max(reach,(free.z-sty.z)/h);
                    must(pelvis.y/h<.41f&&heights[0]<.0035f&&heights[1]>.075f&&free.z-sty.z>.32f,
                         "not a low travelling one-blade trick");
                    shots++;
                }
                if(motion.edge>.999f&&motion.duck<.0001f){
                    if(!count[i])start[i]=d.pose.world;
                    count[i]++;longest=std::max(longest,count[i]/24.f);travel=std::max(travel,len(start[i]-d.pose.world));
                    must(std::max(heights[0],heights[1])>.053f,"coast popped free foot down");
                }else count[i]=0;
                worlds[i]=d.pose.world;
                if(frame){auto drift=worlds[i]-last[i];float v=std::hypot(drift.x,drift.z)*24;speedMax=std::max(speedMax,v);clearance=std::min(clearance,v);}
                last[i]=worlds[i];
                for(int k=0;k<i;k++)separation=std::min(separation,len(worlds[k]-worlds[i]));
            }
        }
    }
    std::cout<<std::fixed<<std::setprecision(4)<<"11 seeds x 120 seconds x 24 Hz, "<<feet<<" posed runner contacts; all clear of shore, rocks, frame edge.\n"
             <<"Bearing blade range "<<minimum<<".."<<maximum<<" m (worst seed/skater/time "<<worstSeed<<"/"<<worstSkater<<"/"<<worstTime<<"), closest skaters "<<separation<<" m.\n"
             <<"Ground speed "<<clearance<<".."<<speedMax<<" m/s; longest uninterrupted one-blade glide "<<longest<<" seconds, travel up to "<<travel<<" m.\n"
             <<shots<<" held shoot-the-duck frames, lowest hips "<<low<<" of head height, free boot lifts "<<lift<<" and reaches "<<reach<<" of head height.\n"
             <<"Claudia present/absent "<<with<<"/"<<without<<"; fitted leggings/skirt/trousers seeds "<<looks[0]<<"/"<<looks[1]<<"/"<<looks[2]<<".\n";
    must(std::abs(minimum)<.003&&std::abs(maximum)<.003,"no planted runner");
    must(separation>1.3f&&clearance<.001f&&speedMax<3.6f,"missing stationary pivot, teleport or contact");
    must(longest>4.5f&&travel>6&&shots>100&&with&&without&&looks[0]&&looks[1]&&looks[2],"missing choreography/wardrobe coverage");
    return 0;
}catch(std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
