#include "../WinterJourney/Superior/shore.hpp"
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
using namespace winter;
namespace {
const char* hostName[]={"Ribbon","Pond","Superior"};
const Camera cameras[]={{170,1050,2.25f},{194,920,2.26f},superior::camera};
struct Metal {Bind j;std::vector<V> hull[2];};
std::array<Metal,5> metals;
std::vector<unsigned char> masks[3];
int host,index_;unsigned seed_;double at;
void must(bool ok,const char* why){if(!ok){
    std::cerr<<hostName[host]<<" skater "<<index_<<" seed "<<seed_<<" at "<<at<<": ";
    throw std::runtime_error(why);
}}
void inputs(){
    std::ifstream f("runners.bin",std::ios::binary);f.exceptions(std::ios::failbit|std::ios::badbit);
    for(auto& m:metals){
        f.read((char*)&m.j,sizeof(Bind));
        for(auto& points:m.hull){unsigned n;f.read((char*)&n,4);must(n>8&&n<500,"bad blade hull");
            points.resize(n);f.read((char*)points.data(),n*sizeof(V));}
    }
    for(int h=0;h<3;h++){
        std::ifstream image(std::array<const char*,3>{"rink.mask","pond.mask","shore.mask"}[h],std::ios::binary);
        masks[h].resize(1280*600);must(bool(image.read((char*)masks[h].data(),1280*600)),"missing mask");
    }
}
struct Sample {Draw d,blade;SkateTrack m;const Bind* j;int metal;};
Sample actual(int i,double t,unsigned seed,const std::vector<Draw>& pond){
    if(host==2){
        auto d=superior::body(i,t,seed),blades=superior::runners(d);
        return {d,blades,superior::track(i,t,seed),&town::joints[d.model],int(blades.model)-16};
    }
    if(host==1)return {pond.at(2*i),pond.at(2*i+1),skateTrack(i,t+seed%29+15,seed),&town::joints[i],3+i};
    Draw d;d.pose=skate(metals[i].j,i,t,seed);return {d,d,skateTrack(i,t,seed),&metals[i].j,i};
}
float horiz(V p){return std::hypot(p.x,p.z);}
V world(const Draw& d,V p){return d.pose.world+ry(d.pose.yaw)(p*d.scale);}
struct Metrics {
    float minY=9,maxY=-9,pivot=0,cluster=99,step=0,rootSpeed=0,drift=0,align=0,leg=0,gravity=0;
    int ice=255;size_t poses=0,points=0,jumps=0;unsigned firstVisit[4]{};
};
enum Move {Stride,LeftPower,RightPower,LeftCoast,RightCoast,Spiral,Jump,Duck,Lunge,Eagle,CarveL,CarveR,SpinL,SpinR,Count};
constexpr unsigned all=(1u<<Count)-1;
void run(){
    inputs();
    std::ofstream coverage("coverage.csv");coverage.exceptions(std::ios::badbit|std::ios::failbit);
    coverage<<"host,slot,seeds,stroke,powerL,powerR,coastL,coastR,spiral,jump,duck,lunge,eagle,carveL,carveR,spinL,spinR,distinct_spin_hand_and_turn_counts\n";
    for(host=0;host<3;host++){
        Metrics z;int n=host==2?4:host==1?2:3;
        std::array<std::array<unsigned,Count>,4> visitSeeds{};
        unsigned leadMoves[4]{};
        for(int batch=0;batch<32;batch++){
            seed_=batch<8?unsigned(batch):shuffleKey(batch);
            int hz=batch<4?60:24;
            unsigned seen[4]{},visit[4]{};int spinVariants[4]{};
            Sample prev[4]{};V lastV[4]{};
            std::vector<Draw> ds;ds.reserve(4);
            for(int frame=0;frame<=hz*202;frame++){
                at=frame/double(hz);
                if(host==1){ds.clear();town::pond({Story::Pond,30,at,seed_,cameras[1]},ds);}
                std::array<V,4> worlds;
                for(index_=0;index_<n;index_++){
                    int i=index_;auto s=actual(i,at,seed_,ds);auto& j=*s.j;auto& m=s.m;auto& p=s.d.pose;
                    auto pos=[&](int k){return world(s.d,p.bones[k](j[k]));};
                    V foot[2]={p.bones[5](j[17]),p.bones[11](j[18])};
                    float h=(j[2].y-j[17].y)/1.54f;
                    float lo[2]={9,9};const auto& metal=metals[s.metal];
                    for(int k=0;k<2;k++){
                        auto b=s.blade.pose.bones[5+k*6];auto rot=ry(s.blade.pose.yaw);V off=s.blade.pose.world;
                        for(auto vertex:metal.hull[k]){
                            V q=off+rot(b(vertex)*s.blade.scale);lo[k]=std::min(lo[k],q.y);
                            // Test the footprint even in flight: the lifted boot is
                            // allowed above the waterline, not a landing on the beach.
                            auto px=cameras[host].project({q.x,0,q.z});int x=int(px.x),y=int(px.y);
                            must(x>=0&&x<1280&&y>=0&&y<600,"runner outside photograph");
                            int alpha=masks[host][1280*y+x];z.ice=std::min(z.ice,alpha);z.points++;
                            must(alpha>=200,"runner outside ice matte");
                        }
                    }
                    z.poses++;float bearing=std::min(lo[0],lo[1]);
                    if(!m.air){z.minY=std::min(z.minY,bearing);z.maxY=std::max(z.maxY,bearing);
                        must(bearing>-.007&&bearing<.004,"missing real steel/ice contact");}
                    worlds[i]=p.world;
                    for(int b=0;b<i;b++)z.cluster=std::min(z.cluster,horiz(worlds[b]-worlds[i]));
                    unsigned mask=0;auto record=[&](Move move,bool characteristic){if(characteristic)mask|=1u<<move;};
                    V hip=p.bones[0]((j[3]+j[9])*.5f);
                    for(int k=0;k<2;k++){
                        int j0=3+k*6;
                        z.leg=std::max(z.leg,std::abs(len(pos(j0+1)-pos(j0))-len(j[j0+1]-j[j0])));
                        z.leg=std::max(z.leg,std::abs(len(pos(j0+2)-pos(j0+1))-len(j[j0+2]-j[j0+1])));
                        record(k==0?LeftPower:RightPower,m.power>.9f&&m.edge==0&&std::abs(foot[k].x)/h>.29f&&foot[k].z/h<-.13f);
                        record(k==0?LeftCoast:RightCoast,m.edge>.99f&&foot[k].y/h>.089f&&lo[1-k]<.003f);
                    }
                    record(Stride,!m.power&&!m.spin&&!m.air&&!m.duck&&!m.eagle&&!m.spiral&&!m.slalom&&!m.lunge&&std::max(foot[0].y,foot[1].y)/h>.115f);
                    record(Spiral,m.spiral>.99f&&foot[1].y/h>.60f&&foot[1].z/h<-.48f&&lo[0]<.003f);
                    record(Jump,m.air>.225f&&bearing>.225f);
                    record(Duck,m.duck>.99f&&foot[1].z/h>.55f&&foot[1].y/h>.115f&&hip.y/j[2].y<.40f&&lo[0]<.003f);
                    record(Lunge,m.lunge>.99f&&(foot[0].z-foot[1].z)/h>.74f&&hip.y/j[2].y<.47f&&std::max(lo[0],lo[1])<.003f);
                    record(Eagle,m.eagle>.99f&&(foot[0].x-foot[1].x)/h>.57f&&dot(p.bones[5].r.z,p.bones[11].r.z)<-.95f&&std::max(lo[0],lo[1])<.003f);
                    if(m.slalom>.99f&&std::max(lo[0],lo[1])<.003f){
                        record(CarveL,m.sway<-.12f&&p.bones[0].r.x.y<-.06f);record(CarveR,m.sway>.12f&&p.bones[0].r.x.y>.06f);
                    }
                    if(frame){
                        auto& old=prev[i];auto& op=old.d.pose;
                        float delta=std::remainder(p.yaw-op.yaw,2*pi);
                        V v=(p.world-op.world)*float(hz);
                        z.rootSpeed=std::max(z.rootSpeed,horiz(v));
                        if(m.air>.001f&&old.m.air>.001f&&frame>1&&lastV[i].y!=0&&m.air<.229f&&old.m.air>.09f){
                            z.gravity=std::max(z.gravity,std::abs((v.y-lastV[i].y)*hz+9.587f));z.jumps++;
                        }
                        for(int k:{2,4,5,7,8,10,11,13,14})
                            z.step=std::max(z.step,len(pos(k)-world(old.d,op.bones[k](j[k])))/h*hz);
                        if(m.spin>.99999f&&old.m.spin>.99999f){
                            V a=world(s.d,foot[0]),b=world(old.d,op.bones[5](j[17]));
                            z.pivot=std::max(z.pivot,len(a-b));
                            if(foot[1].y/h>.24f&&lo[0]<.002f){
                                record(SpinL,delta*hz<-.9f);record(SpinR,delta*hz>.9f);
                                spinVariants[i]|=1<<(int(std::lround(std::abs(m.turn/std::max(.0001f,ease(m.spinU)))/(2*pi)))-1+(delta>0?3:0));
                            }
                        }
                        if((m.eagle>.999f||m.edge>.999f||m.slalom>.999f)&&horiz(v)>.2f){
                            V blade=ry(p.yaw)(p.bones[lo[0]<lo[1]?5:11].r.z);
                            z.align=std::max(z.align,std::abs(v.x*blade.z-v.z*blade.x)/horiz(v));
                        }
                        if(m.eagle>.30f&&m.eagle<.99f&&horiz(v)>.2f){
                            auto axis=ry(p.yaw)(p.bones[5].r.z);
                            float sideways=std::abs(v.x*axis.z-v.z*axis.x)/horiz(v);
                            if(sideways>.49f)must(lo[0]>.009f*h&&lo[1]<.003f,"spread-eagle swivel on loaded runner");
                        }
                        if(m.spin>.999f||m.edge>.999f||m.duck>.999f||m.spiral>.999f){
                            V bearingFoot=foot[lo[0]<lo[1]?0:1];
                            // Pelvis projection is a conservative proxy for balance;
                            // the forward-leaning torso offsets the free leg in a spiral.
                            z.drift=std::max(z.drift,horiz(hip-bearingFoot)/h);
                        }
                        lastV[i]=v;
                    }
                    seen[i]|=mask;
                    double age=at-(host==0?seed_%125:0);
                    if(age>=0&&age<(host==0?76:48))visit[i]|=mask;
                    if(frame%307==0){
                        auto revisit=[&](double stamp,unsigned seed){
                            std::vector<Draw> q;
                            if(host==1)town::pond({Story::Pond,30,stamp,seed,cameras[1]},q);
                            return actual(i,stamp,seed,q).d.pose;
                        };
                        auto far=revisit(86400.375,~seed_);
                        auto fresh=revisit(at,seed_);
                        auto repeated=revisit(86400.375,~seed_);
                        must(!std::memcmp(&fresh,&p,sizeof(Pose))&&!std::memcmp(&far,&repeated,sizeof(Pose)),"reverse seek differs");
                    }
                    prev[i]=s;
                }
            }
            for(int i=0;i<n;i++){
                // Spin handedness is chosen per event, not guaranteed both ways in a single seven-lap phrase.
                unsigned nonSpin=(1u<<SpinL)-1;
                if((seen[i]&nonSpin)!=nonSpin||!(seen[i]&~nonSpin)){
                    std::cerr<<"seed/skater "<<seed_<<'/'<<i<<" observed "<<std::hex<<seen[i]<<std::dec<<'\n';
                    must(false,"not all poses reached in a full phrase");
                }
                for(int bit=0;bit<Count;bit++)visitSeeds[i][bit]+=bool(visit[i]&(1u<<bit));
                z.firstVisit[i]|=spinVariants[i];
            }
            if(host==2){
                std::vector<Draw> outfit;superior::perform({Story::ShoreSkate,20,at,seed_,cameras[2]},outfit,30);
                town::dressClaudia(seed_,outfit);
                int lead=outfit.front().model==town::Claudia?(outfit.back().model==28?1:outfit.back().model==29?2:0):3;
                must(outfit.size()==size_t(10+(lead==1||lead==2))&&outfit[4].model==30&&outfit[7].model==31,"optional cast garments changed");
                if(lead==1||lead==2)must(!std::memcmp(&outfit.front().pose,&outfit.back().pose,sizeof(Pose)),"Claudia garment not registered");
                leadMoves[lead]|=seen[0];
            }
        }
        unsigned least=32;for(int i=0;i<n;i++){
            must(z.firstVisit[i]==63,"missing spin count/hand combination");
            coverage<<hostName[host]<<','<<(i+1)<<",32";
            for(auto count:visitSeeds[i]){least=std::min(least,count);coverage<<','<<count;}
            coverage<<",6\n";
        }
        if(host==2)for(auto moves:leadMoves)must(moves==all,"lead substitute or Claudia look missing a move");
        std::cout<<std::fixed<<std::setprecision(5)<<hostName[host]<<": "<<z.poses<<" poses, "<<z.points<<" hull projections; min mask "<<z.ice
                 <<", bearing "<<z.minY<<".."<<z.maxY<<" m, pivot "<<z.pivot<<" m, separation "<<z.cluster<<" m; peak XY "
                 <<z.rootSpeed<<" m/s, normalized extremity "<<z.step<<" m/s, pelvis-to-support "<<z.drift<<" m, axis cross-slip "
                 <<z.align<<", limb error "<<z.leg<<" m, ballistic acceleration error "<<z.gravity<<" m/s2 ("<<z.jumps<<" samples); every move, every skater in >= "<<least<<" / 32 usual visits.\n"<<std::flush;
        must(least>=2&&z.pivot<.001f&&z.cluster>.98f&&z.rootSpeed<3.6f&&z.step<17&&z.drift<.22f&&z.align<.21f&&z.leg<.0005f&&z.gravity<.08f,"motion bounds");
    }
    host=1;int planted=0;
    for(unsigned seed:{4u,23u,43u})for(int frame=0;frame<2400;frame++){
        std::vector<Draw> ds;town::pond({Story::Pond,30,frame/20.,seed,cameras[1]},ds);
        for(int i:{0,2})for(auto foot:ds[i].pose.soles){
            auto q=world(ds[i],foot);if(std::abs(q.y-.034f)>.005f)continue;
            auto px=cameras[1].project(q);int x=int(px.x),y=int(px.y);
            must(x>=0&&x<1280&&y>=0&&y<600&&masks[1][1280*y+x]>=200,"player study pond contact");planted++;
        }
    }
    must(planted>9000,"missing legacy pond contact density");
    std::cout<<"Unchanged main-study pond cue/height mask: "<<planted<<" contacts.\n";
}
}
int main(){try{run();return 0;}catch(std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
