#include "polar_wardrobe.hpp"
#include "../visits.hpp"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <limits>
using namespace winter;
using namespace winter::fauna;
namespace {
struct Vertex {V p,n;float uv[2],w[4];uint8_t b[4];};
static_assert(sizeof(Vertex)==52);
struct Bounds {
    V lo{1e6f,1e6f,1e6f},hi{-1e6f,-1e6f,-1e6f};
    void add(V p){
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
};
struct ModelHull{Bounds bone[17];std::vector<Vertex> vertices;};
std::vector<ModelHull> readHulls(){
    std::ifstream f("Build\\wildlife.pak",std::ios::binary);
    auto word=[&]{uint32_t x;f.read((char*)&x,4);return x;};
    char magic[8];f.read(magic,8);if(std::memcmp(magic,"WINTER01",8))throw std::runtime_error("wildlife pack");
    for(unsigned n=word();n--;){auto bytes=word();f.seekg(bytes,std::ios::cur);}
    std::vector<ModelHull> models(word());
    for(auto& m:models){
        f.seekg(19*12,std::ios::cur);
        for(unsigned n=word();n--;){
            auto verts=word(),indices=word();f.seekg(12,std::ios::cur);
            for(unsigned k=0;k<verts;k++){Vertex v;f.read((char*)&v,sizeof(v));m.vertices.push_back(v);
                for(int j=0;j<4;j++)if(v.w[j]>0)m.bone[v.b[j]].add(v.p);}
            f.seekg(indices*4,std::ios::cur);
        }
    }
    if(!f)throw std::runtime_error("short wildlife pack");return models;
}
Camera camera(int n){return n==4?Camera{275,1020,2.2f}:n==29?Camera{245,1030,1.96f}:Camera{190,1020,2.14f};}
int fails=0;
void require(bool ok,const char* why){if(!ok){++fails;std::fprintf(stderr,"FAIL %s\n",why);}}
struct Extent{float lo=1e6f,hi=-1e6f;void add(float v){lo=std::min(lo,v);hi=std::max(hi,v);}};
struct PlaneCheck {int front=0,back=0,cut=0;float worst=0,when=0;int model=0;};
void measure(const Scene&s,const Draw&d,const ModelHull& hull,const PhotoTree&t,PlaneCheck& tally){
    constexpr float left[]={-40/289.f,-12/56.f,-45/128.f,-31/106.f},right[]={54/289.f,11/56.f,46/128.f,35/106.f};
    auto project=[&](V p){return s.cam.project(p).x;};
    float l=project(treeFloor(t,left[t.model]*t.scale,0)),r=project(treeFloor(t,right[t.model]*t.scale,0));
    Extent plane,x;V normal=ry(t.pose.yaw)({0,0,1});
    for(int b=0;b<17;b++){
        auto box=hull.bone[b];if(box.hi.x<box.lo.x)continue;
        for(float xx:{box.lo.x,box.hi.x})for(float y:{box.lo.y,box.hi.y})for(float z:{box.lo.z,box.hi.z}){
            V p=site(d,b,{xx,y,z});x.add(project(p));plane.add(dot(p-t.pose.world,normal));
        }
    }
    if(x.hi<l||x.lo>r)return;
    if(plane.lo<=0&&plane.hi>=0){
        // The broad phase bounds even the .001-weight end of a blended
        // shoulder. Tighten any ambiguous result against the actual skin.
        plane={};x={};auto rot=ry(d.pose.yaw);
        for(auto&v:hull.vertices){
            V p{};for(int j=0;j<4;j++)if(v.w[j]>0)p=p+d.pose.bones[v.b[j]](v.p)*v.w[j];
            p=d.pose.world+rot(p*d.scale);x.add(project(p));
            bool placing=d.model==Walker&&(s.plate==4||(s.plate==29&&!s.meadowCourt));
            if(placing&&v.b[0]>=9&&v.b[0]<=14){
                int k=(v.b[0]-9)/3;
                if(t.model==(s.plate==4?2+k:1-k)&&s.time>=forestSeated[k]-2.97&&
                   s.time<=forestSeated[k]+1.5&&p.y>photoLeader(t).y-.045f)continue;
            }
            plane.add(dot(p-t.pose.world,normal));
        }
        if(x.hi<l||x.lo>r)return;
    }
    if(plane.lo>0)++tally.front;else if(plane.hi<0)++tally.back;
    else {++tally.cut;float intrusion=std::min(-plane.lo,plane.hi);
        if(intrusion>tally.worst){tally.worst=intrusion;tally.when=float(s.time);tally.model=d.model;}}
}
void checkPaths(bool soles,bool meadowOnly){
    auto hulls=readHulls();float maxArm=0,maxGrip=0,maxSeated=0,maxStep=0,maxStamp=0,minHearth=100;
    float reachWhen=0,hearthWhen=0;int reachPlate=0,reachHand=0;bool hearthGuest=false;
    for(int n:{2,4,29})for(bool cross:{false,true})for(auto species:{Story::Deer,Story::Yeti}){
        if(meadowOnly&&(n!=29||species!=Story::Yeti))continue;
        int layouts=n==29&&cross?2:1;
        for(int layout=0;layout<layouts;layout++){
            Scene s{species,n,0,0,camera(n),cross,layout!=0},host=s;if(layout)host.story=Story::Snowballs;
            std::vector<PhotoTree> trees;photoTrees(host,true,false,trees);PlaneCheck tally[2];
            for(unsigned seed:{0u,23u,43u}){
                s.seed=seed;V old[2]{};
                int rate=n==4||(n==29&&species==Story::Yeti)?60:30;
                int frames=(!cross&&n!=4?(n==29&&species==Story::Yeti?110:90):40)*rate;
                for(int i=0;i<=frames;i++){
                    s.time=double(i)/rate;std::vector<Draw> d;wildlife(s,d);
                    for(auto&a:d){
                        for(size_t h=0;h<trees.size();h++)measure(s,a,hulls[a.model],trees[h],tally[h]);
                        if(a.model==Walker){
                            auto casting=actor(s,groundLane(n),Walker,0);
                            for(int k=0;k<2;k++){
                                auto foot=step(s,casting,k,s.time);if(foot.swing>.0001f)continue;
                                int b=5+3*k;auto pad=rigs[Walker][b];pad.y=0;
                                V toe{.04f,0,.15f};
                                maxStamp=std::max(maxStamp,len(site(a,b,pad+toe)-
                                    (foot.sole+ry(foot.yaw)(toe*a.scale))));
                                if(n==29&&!layout)for(auto shelf:{std::array<float,4>{166,275,388,397},{647,712,370,384}})
                                    for(float z:{-.10f,.22f})for(float x:{-.11f,.11f}){
                                        auto xy=s.cam.project(site(a,b,pad+V{x,0,z}));
                                        float scale=.39f*(shelf[3]-245)/211.f;
                                        float separation=std::hypot((xy.x-std::clamp(xy.x,shelf[0],shelf[1]))/(124*scale),
                                                                    (xy.y-std::clamp(xy.y,shelf[2],shelf[3]))/(38*scale));
                                        if(separation<minHearth){minHearth=separation;hearthWhen=float(s.time);hearthGuest=cross;}
                                    }
                            }
                        }
                        if(cross&&(i==0||i==frames)){
                            bool left=s.cam.project(a.pose.world).x<0;
                            for(int b=0;b<17;b++)for(float x:{-.54f,.54f})for(float z:{-.54f,.54f}){
                                V p=site(a,b,rigs[a.model][b])+V{x,0,z}*a.scale;
                                float px=s.cam.project(p).x;require(left?px<0:px>1280,"visible geometry at guest boundary");
                            }
                        }
                        if(soles)for(int leg=0;leg<(a.model==Walker?2:4);leg++){
                            int bone=5+leg*3;auto p=rigs[a.model][bone];p.y=0;
                            for(float z:{-.04f,.12f}){
                                V sole=site(a,bone,p+V{0,0,z});
                                if(sole.y<.003f){V xy=s.cam.project(sole);
                                    if(xy.x>=0&&xy.x<1280&&xy.y>=0&&xy.y<600)
                                        std::printf("%d %d %u %d %.3f %.3f %.3f\n",n,int(cross),a.model,leg,float(s.time),xy.x,xy.y);}
                            }
                        }
                    }
                    if(species!=Story::Yeti)continue;
                    auto&a=d[0];std::vector<Draw> stars;forestStars(s,stars);
                    if(n==2||layout){require(stars.empty(),"protect one-tree cabin and occupied court");continue;}
                    require(stars.size()==2,"two props throughout visit");
                    for(int k=0;k<2;k++){
                        auto&star=stars[k];int shoulder=9+3*k;
                        for(int j=shoulder+1;j<=shoulder+2;j++){
                            float gap=len(site(a,j,rigs[Walker][j])-site(a,j-1,rigs[Walker][j]));
                            if(gap>maxArm){maxArm=gap;reachWhen=float(s.time);reachPlate=n;reachHand=k;}
                        }
                        if(s.time<=forestSeated[k]+.2)maxGrip=std::max(maxGrip,len(site(star,0,forestStemGrip)-site(a,shoulder+2,forestGrip(k))));
                        if(s.time>=forestSeated[k])maxSeated=std::max(maxSeated,
                            len(star.pose.world+V{0,.020f,0}-photoLeader(trees[1-k])));
                        if(i)maxStep=std::max(maxStep,len(star.pose.world-old[k]));old[k]=star.pose.world;
                    }
                }
            }
            for(size_t h=0;h<trees.size();h++){
                auto&c=tally[h];if(!soles)std::printf("%02d %c %s layout%d card%u front/back/cut %d/%d/%d worst %.4fm at %.2fs model%d\n",
                    n,cross?'G':'S',species==Story::Yeti?"yeti":"deer",layout,trees[h].model,c.front,c.back,c.cut,c.worst,c.when,c.model);
                require(!c.cut,"mixed depth while projected onto card");
            }
        }
    }
    if(!soles)std::printf("Star arms join %.6f (plate %d hand %d at %.2fs), grip %.6f socket %.6f max 60Hz delta %.5f planted toe vs stamp %.6f\n",maxArm,reachPlate,reachHand,reachWhen,maxGrip,maxSeated,maxStep,maxStamp);
    require(maxArm<.002f&&maxGrip<.0002f&&maxSeated<.0002f&&maxStep<.12f,"unbroken links, hand registration, seating");
    require(maxStamp<.0001f,"native oriented stamp vs skinned sole");
    if(!soles)std::printf("Meadow planted toe/heel envelope vs either optional hearth: %.2f fire-ring radii at %.2fs (%s)\n",
        minHearth,hearthWhen,hearthGuest?"guest":"primary");
    require(minHearth>1.f,"plantar envelope enters optional hearth");
}
}
int main(int argc,char**argv){
    if(argc==2&&!std::strcmp(argv[1],"--cards")){
        for(int n:{2,4,29}){
            Scene s{Story::Quiet,n,0,23,camera(n)};std::vector<PhotoTree> ts;photoTrees(s,true,false,ts);
            for(auto&t:ts){auto p=t.pose.world;
                std::printf("CARD %d %u %.8g %.8g %.8g %.8g %.8g\n",n,t.model,p.x,p.y,p.z,t.pose.yaw,t.scale);}
        }return 0;
    }
    if((argc==6||argc==7)&&(!std::strcmp(argv[1],"--pose")||!std::strcmp(argv[1],"--visit-pose"))){
        int n=std::atoi(argv[2]);Scene s{Story::Yeti,n,std::atof(argv[3]),argc==7?unsigned(std::atoi(argv[6])):23u,camera(n),std::atoi(argv[4])!=0};
        if(std::atoi(argv[5]))s.story=Story::Deer;
        std::vector<Draw> d;
        if(!std::strcmp(argv[1],"--visit-pose")){
            Scene host=s;host.story=n==29?Story::Bears:Story::Deer;host.crossing=false;host.time+=arrivalStart(s.seed);wildlife(host,d);
        }
        if(!s.crossing||s.time<trailSeconds)wildlife(s,d);forestStars(s,d);
        for(auto&a:d){
            auto vec=[](V v){std::printf(" %.9g %.9g %.9g",v.x,v.y,v.z);};
            std::printf("%u %.9g %.9g",wardrobeModel(a,d),a.scale,a.pose.yaw);vec(a.pose.world);
            for(auto&b:a.pose.bones){vec(b.r.x);vec(b.r.y);vec(b.r.z);vec(b.offset);}std::puts("");
        }return 0;
    }
    for(auto scene:std::array<Scene,5>{{{Story::Yeti,29,-.001},{Story::Bears,29,60},
        {Story::Snowballs,29,60},{Story::Quiet,29,60},{Story::Yeti,22,60}}}){
        std::vector<Draw> d;forestStars(scene,d);require(d.empty(),"no stars before call, after cut, or on another act");
    }
    checkPaths(argc>1&&!std::strcmp(argv[1],"--soles"),argc>1&&!std::strcmp(argv[1],"--meadow"));return fails?1:0;
}
