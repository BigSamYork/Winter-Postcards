#include "cast.hpp"
#include "../visits.hpp"
#include "../NorthVillage/village31.hpp"
#include <fstream>
#include <iostream>
#include <limits>
using namespace winter;
namespace {
void need(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
struct Vertex{V p,n;float uv[2],w[4];uint8_t j[4];};
struct Part{unsigned kind;std::vector<Vertex> v;};
std::vector<std::vector<Part>> models;
void load(){
    std::ifstream f("Build\\cast.pak",std::ios::binary);f.exceptions(std::ios::badbit|std::ios::failbit);
    auto read=[&](auto* p,size_t n){f.read((char*)p,n*sizeof(*p));};
    auto u=[&](){unsigned k;read(&k,1);return k;};
    char magic[8];read(magic,8);need(std::string(magic,8)=="WINTER01","pack header");
    for(unsigned n=u();n--;){unsigned bytes=u();f.seekg(bytes,std::ios::cur);}
    const auto rigs=std::size(town::joints);
    models.resize(u());need(models.size()==rigs+3,"expected base rigs, two garments and a buildable snowman");
    for(unsigned k=0;k<models.size();k++){
        Bind b;read(b.data(),19);
        for(unsigned i=0;i<19;i++)need(len(b[i]-(k==30?V{}:town::joints[k<rigs?k:town::Claudia][i]))<.000001f,"stale packed bind");
        for(unsigned n=u();n--;){
            unsigned nv=u(),ni=u();u();u();unsigned kind=u();std::vector<Vertex> v(nv);read(v.data(),nv);
            std::vector<unsigned> ids(ni);read(ids.data(),ni);std::sort(ids.begin(),ids.end());
            ids.erase(std::unique(ids.begin(),ids.end()),ids.end());Part p{kind};
            for(auto ix:ids)p.v.push_back(v.at(ix));models[k].push_back(std::move(p));
        }
    }
}
V point(const Draw& d,int bone,V p){return d.pose.world+ry(d.pose.yaw)(d.pose.bones[bone](p)*d.scale);}
V skin(const Draw& d,Vertex v){V p{};for(int k=0;k<4;k++)if(v.w[k])p=p+point(d,v.j[k],v.p)*v.w[k];return p;}
struct Bounds{float xmin=1e4f,xmax=-1e4f,zmin=1e4f,zmax=-1e4f;
    void add(V v){xmin=std::min(xmin,v.x);xmax=std::max(xmax,v.x);zmin=std::min(zmin,v.z);zmax=std::max(zmax,v.z);}
};
Bounds footprint(const Draw& d){Bounds box;for(const auto& p:models[d.model])for(auto& v:p.v)box.add(skin(d,v));return box;}
float gap(Bounds a,Bounds b){return std::hypot(std::max({0.f,a.xmin-b.xmax,b.xmin-a.xmax}),std::max({0.f,a.zmin-b.zmax,b.zmin-a.zmax}));}
struct Silhouette{
    static constexpr int N=16;
    std::array<float,N> lo,hi;
    Silhouette(){lo.fill(1e4f);hi.fill(-1e4f);}
    void add(V p){
        static const auto axes=[](){std::array<V,N> d{};for(int i=0;i<N;i++)d[i]={std::cos(pi*i/N),0,std::sin(pi*i/N)};return d;}();
        for(int i=0;i<N;i++){float u=dot(p,axes[i]);lo[i]=std::min(lo[i],u);hi[i]=std::max(hi[i],u);}
    }
    float clearance(const Silhouette& q)const{
        float s=0;for(int i=0;i<N;i++)s=std::max({s,q.lo[i]-hi[i],lo[i]-q.hi[i]});return s;
    }
};
const Draw& one(const std::vector<Draw>& v,unsigned id){for(auto& d:v)if(d.model==id)return d;throw std::runtime_error("missing actor");}
}
int main(){try{
    load();Scene s{Story::Nativity,4,0,43,{275,1020,2.20f}};
    float minHeight=1,drift=0,join=0,closest=10,postGap=10,down=10,up=-1,inkstep[4]{},firstX=0,travel=0;
    int least=4,nloaded[4]{},ntime=0;V locks[4]{};bool locked[4]{};
    std::ofstream csv("Build\\sheep-contacts.csv");csv<<"seconds,LH_m,LF_m,RH_m,RF_m,nose_m,supports,root_x_m,root_z_m\n";
    for(int frame=0;frame<=24*240;frame++){
        float t=frame/240.f;s.time=t;std::vector<Draw> v;town::nativity(s,v);auto& d=one(v,13);auto& j=town::joints[13];
        float heights[4]={1,1,1,1},nose=1;int supports=0;
        for(auto& p:models[13]){
            if(p.kind==4){for(auto& vert:p.v){int k=(vert.j[0]-5)/3;heights[k]=std::min(heights[k],skin(d,vert).y);}}
            else if(p.kind==3&&p.v.front().j[0]==2)for(auto& vert:p.v)nose=std::min(nose,skin(d,vert).y);
        }
        bool timing=frame>=480&&frame<480+214;
        if(timing)ntime++;
        for(int k=0;k<4;k++){
            int f=3+3*k;V mark=point(d,f+2,town::sheep::hoof(k));minHeight=std::min(minHeight,heights[k]);
            inkstep[k]=std::max(inkstep[k],heights[k]);bool plant=heights[k]<.000002f;
            if(plant){if(locked[k])drift=std::max(drift,len(mark-locks[k]));else locks[k]=mark;++supports;}
            locked[k]=plant;if(timing&&plant)nloaded[k]++;
            join=std::max({join,len(point(d,f,j[f])-point(d,0,j[f])),
                len(point(d,f,j[f+1])-point(d,f+1,j[f+1])),len(point(d,f+1,j[f+2])-point(d,f+2,j[f+2]))});
        }
        least=std::min(least,supports);
        down=std::min(down,nose);up=std::max(up,nose);if(!frame)firstX=d.pose.world.x;travel=std::max(travel,firstX-d.pose.world.x);
        if(frame%10==0){
            Bounds a=footprint(d);
            for(unsigned id:{3,4,22,23,24,11})closest=std::min(closest,gap(a,footprint(one(v,id))));
            // A rotated lamb's AABB spans considerable empty space by its
            // muzzle. A separating projection is still a conservative gap.
            Silhouette lamb,posts[4];auto& hut=one(v,12);
            for(auto& part:models[13])for(auto& vtx:part.v)lamb.add(skin(d,vtx));
            for(auto& part:models[12]){
                if(std::none_of(part.v.begin(),part.v.end(),[](auto& v){return v.p.y==0;}))continue;
                for(auto& vtx:part.v){auto p=vtx.p;posts[(p.x>0)*2+(p.z>0)].add(skin(hut,vtx));}
            }
            for(auto& post:posts){need(post.hi[0]>post.lo[0],"missing packed post");postGap=std::min(postGap,lamb.clearance(post));}
            csv<<t;for(float y:heights)csv<<','<<y;csv<<','<<nose<<','<<supports<<','<<d.pose.world.x<<','<<d.pose.world.z<<'\n';
        }
    }
    std::cout<<"24 s @240 Hz: hoof minima "<<minHeight<<" m; minimum supports "<<least<<"; locked-mark drift "<<drift
      <<" m; max upper/knee/distal seam "<<join<<" m; packed muzzle "<<down<<".."<<up<<" m; travel X "<<travel<<" m; minimum horizontal AABB clearance from five fully skinned people + crib @24 Hz "<<closest<<" m.\n";
    for(int k=0;k<4;k++){float duty=float(nloaded[k])/ntime;std::cout<<"leg "<<k<<" midwalk duty "<<duty<<", peak cloven-hoof lift "<<inkstep[k]<<" m\n";
        need(duty>.61f&&duty<.70f&&inkstep[k]>.027f&&inkstep[k]<.05f,"wrong cadence or lift");}
    need(minHeight>-.0001f&&least>=2&&drift<.0004f&&join<.00005f&&down<.06f&&down>0&&up-down>.24f&&travel>.58f&&closest>.14f,"sheep body/contact envelope");
    std::cout<<"Minimum lamb to any packed post (conservative separating projection @24 Hz): "<<postGap<<" m\n";
    need(postGap>.01f,"lamb/post clearance");
    for(auto host:std::array<std::pair<int,Camera>,3>{{{2,{190,1020,2.14f}},{26,{235,960,2.27f}},{29,{245,1030,1.96f}}}}){
        auto [plate,cam]=host;unsigned seed=0;while(seed<100000&&visits({Story::Quiet,plate,0,seed,cam}).cast!=Guest::Nativity)++seed;
        need(seed<100000,"no guest");auto mark=stageMark(plate,Guest::Nativity);float ymin=1000,ymax=0,xmin=2000,xmax=0;
        for(int i=0;i<=24*24;i++){s.time=i/24.;std::vector<Draw> d;town::nativity(s,d);moveStage(d,0,s.cam.ground(879,542),cam.ground(mark.x,mark.y),mark.z);
            auto& l=one(d,13);need(std::abs(l.scale-.819f*mark.z)<.00001f,"guest scale");
            for(int k=0;k<4;k++){V at=point(l,5+3*k,town::sheep::hoof(k));V p=cam.project(at);
                xmin=std::min(xmin,p.x);xmax=std::max(xmax,p.x);ymin=std::min(ymin,p.y);ymax=std::max(ymax,p.y);}
        }
        std::cout<<"Quiet "<<plate<<", visit seed "<<seed<<", scale "<<mark.z<<", hooves x "<<xmin<<".."<<xmax<<" y "<<ymin<<".."<<ymax<<"\n";
        need(xmin>0&&xmax<1280&&ymin>0&&ymax<600,"offstage cameo");
    }
    float handoff=0;for(int i=0;i<=5200;i++){Scene v{Story::Village,31,i*.01,31,village31::camera};std::vector<Draw> o;village31::perform(v,o);
        need(std::count_if(o.begin(),o.end(),[](auto& d){return d.model==7;})==1,"duplicate Claudia");
        auto a=village31::detail::resident(v,0,float(v.time)),b=village31::detail::resident(v,1,float(v.time));const auto& lamp=one(o,10);
        handoff=std::max(handoff,std::min(len(lamp.pose.world-a.tip[1]),len(lamp.pose.world-b.tip[0])));
    }
    std::cout<<"Two full village exchanges at 100 Hz; nearest hand-to-lantern origin "<<handoff<<" m\n";need(handoff<.00001f,"lantern detached");
    s={Story::Gifts,11,13.9,43,{344,960,2.03f}};std::vector<Draw> p;town::incidental(s,p);
    need(std::count_if(p.begin(),p.end(),[](auto& d){return d.model==7;})==1,"Claudia duplicated on sidewalk");
    unsigned seeds[3]{},pop[3]{};
    for(unsigned seed=0;seed<256;seed++){
        std::vector<Draw> d{one(p,town::Claudia)};town::dressClaudia(seed,d);
        unsigned look=d.size()==1?0:d.back().model-27;
        need(look<3,"unknown wardrobe piece");if(!pop[look]++)seeds[look]=seed;
    }
    float hem[3]={0,10,10};V lowBind[3]{};double lowTime[3]{};
    for(unsigned look=0;look<3;look++){
        need(pop[look]>0,"missing Claudia look");
        for(bool parcel:{false,true})for(int tick=0;tick<=40*12;tick++){
            Scene v{parcel?Story::Gifts:Story::Village,parcel?11:31,tick/12.,seeds[look],parcel?s.cam:village31::camera};
            std::vector<Draw> o;if(parcel)town::ParcelVisit(v).draw(o);else village31::perform(v,o);
            auto n=o.size();town::dressClaudia(v.seed,o);
            need(o.size()==n+(look!=0)&&(!look||o.back().model==27+look),"outfit changed during a visit");
            if(look)for(const auto& part:models[o.back().model])for(const auto& vert:part.v){
                float y=skin(o.back(),vert).y;
                if(y<hem[look]){hem[look]=y;lowBind[look]=vert.p;lowTime[look]=v.time;}
            }
        }
    }
    std::cout<<"Claudia looks (leggings/skirt/snow pants): "<<pop[0]<<"/"<<pop[1]<<"/"<<pop[2]
             <<" of 256 seeds; stable on both cards through approach, handoff and departure. Minimum skirt/pants clearance "
             <<hem[1]<<"/"<<hem[2]<<" m.\n";
    if(hem[1]<=0)std::cerr<<"Low skirt vertex at "<<lowTime[1]<<" s: bind "
        <<lowBind[1].x<<", "<<lowBind[1].y<<", "<<lowBind[1].z<<"\n";
    need(hem[1]>0&&hem[2]>0,"Claudia garment entered the ground");
    return 0;
}catch(std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
