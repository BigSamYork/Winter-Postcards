#include "../NorthVillage/village31.hpp"
#include <fstream>
#include <iostream>
using namespace winter;
namespace {
struct Vertex{V p,n;float uv[2],w[4];uint8_t b[4];};
struct Model{std::vector<Vertex> gloves[2],body;std::vector<unsigned> tris;};
std::vector<Model> load(){
    std::ifstream f("..\\Cast\\Build\\cast.pak",std::ios::binary);f.exceptions(std::ios::badbit|std::ios::failbit);
    auto rd=[&](auto* p,size_t n){f.read((char*)p,n*sizeof(*p));};auto u=[&](){unsigned i;rd(&i,1);return i;};
    f.seekg(8);for(unsigned n=u();n--;){auto bytes=u();f.seekg(bytes,std::ios::cur);}
    std::vector<Model> m(u());
    for(auto& d:m){Bind bind;rd(bind.data(),19);for(unsigned n=u();n--;){
        unsigned nv=u(),ni=u();u();u();u();
        std::vector<Vertex> v(nv);std::vector<unsigned> ix(ni);rd(v.data(),nv);rd(ix.data(),ni);
        std::vector<int> index(nv,-1);std::vector<bool> used(nv);
        for(unsigned j:ix)if(!used[j]){
            used[j]=true;int b=v[j].b[0];if(b==8||b==14)d.gloves[b==14].push_back(v[j]);
            if(b<=1||b==3||b==4||b==9||b==10){index[j]=int(d.body.size());d.body.push_back(v[j]);}
        }
        for(unsigned j=0;j<ni;j+=3)if(index[ix[j]]>=0&&index[ix[j+1]]>=0&&index[ix[j+2]]>=0)
            for(int k=0;k<3;k++)d.tris.push_back(index[ix[j+k]]);
    }}return m;
}
V skin(const Pose& p,const Vertex& v){V q{};for(int i=0;i<4;i++)if(v.w[i])q=q+p.bones[v.b[i]](v.p)*v.w[i];return q;}
struct Stats{int n=0;float clearance=99,down=99,zmin=99,zmax=-99,angle=0;};
void inspect(Stats& stat,const Model& m,const town::Rig& r,int k){
    // Work in the actor's current heading, not camera X. These are the actual
    // skinned glove vertices and triangles of the dressed trunk/hips/thighs.
    float ymin=9,ymax=-9,zmin=9,zmax=-9,inner=9,outer=-9,sign=k?-1.f:1.f;
    for(auto& v:m.gloves[k]){V p=skin(r.pose,v);ymin=std::min(ymin,p.y);ymax=std::max(ymax,p.y);
        zmin=std::min(zmin,p.z);zmax=std::max(zmax,p.z);inner=std::min(inner,sign*p.x);}
    if(m.gloves[k].empty()||m.tris.empty())throw std::runtime_error("missing mesh");
    std::vector<V> body;body.reserve(m.body.size());for(auto& v:m.body)body.push_back(skin(r.pose,v));
    for(unsigned i=0;i<m.tris.size();i+=3){
        V p[3]={body[m.tris[i]],body[m.tris[i+1]],body[m.tris[i+2]]};
        if(std::max({p[0].z,p[1].z,p[2].z})<zmin||std::min({p[0].z,p[1].z,p[2].z})>zmax)continue;
        for(int e=0;e<3;e++){
            V a=p[e],b=p[(e+1)%3];if(a.y>=ymin&&a.y<=ymax)outer=std::max(outer,sign*a.x);
            for(float level:{ymin,ymax})if((a.y<level)!=(b.y<level))
                outer=std::max(outer,sign*mix(a.x,b.x,(level-a.y)/(b.y-a.y)));
        }
    }
    int f=6+6*k;const auto& j=town::joints[r.id];V contact=j[f+2]+unit(j[f+2]-j[f+1])*(.034f*j[2].y);
    V arm=r.pose.bones[f+2](contact)-r.shoulder(k);auto axes=r.pose.bones[1].r;
    float l=len(j[f+1]-j[f])+len(contact-j[f+1]),z=dot(arm,axes.z)/l;
    stat.clearance=std::min(stat.clearance,(inner-outer)*r.scale);stat.down=std::min(stat.down,-dot(arm,axes.y)/l);
    stat.zmin=std::min(stat.zmin,z);stat.zmax=std::max(stat.zmax,z);++stat.n;
}
}
int main(){try{
    auto m=load();Stats stat[3];Scene s{Story::Gifts,11,0,43,{344,960,2.03f}};town::ParcelVisit parcel(s);
    for(int f=0;f<=60*20;f++){
        float t=f/20.f;
        for(unsigned id:{0,1,2,5,6,8}){
            auto r=town::walker(id,s.cam,t,553,430,-121,110,1.f,.11f,0);
            for(int k=0;k<2;k++)inspect(stat[0],m[id],r,k);
            if(f){auto prev=town::walker(id,s.cam,t-.05f,553,430,-121,110,1.f,.11f,0);
                stat[0].angle=std::max(stat[0].angle,std::abs(std::remainder(r.pose.yaw-prev.pose.yaw,2*pi)));}
        }
        if(t<8.15f||(t>=17.65f&&t<=32)){
            auto a=parcel.body(0,t),b=parcel.body(1,t);parcel.hands(b,1,t,parcel.parcels(a,b,t));
            for(int k=0;k<2;k++)inspect(stat[1],m[b.id],b,k);
            stat[1].angle=std::max(stat[1].angle,std::abs(std::remainder(b.pose.yaw-parcel.route(1,t-.05f).yaw,2*pi)));
        }
        if(t<=52)for(int who=0;who<2;who++){
            Scene v{Story::Village,31,t,31,village31::camera};auto r=village31::detail::resident(v,who,t);
            float beat=village31::detail::phase(t,26.f);int free=who?1:0;
            if(beat<7.8f||beat>11.1f){
                inspect(stat[2],m[r.id],r,free);
                stat[2].angle=std::max(stat[2].angle,std::abs(std::remainder(r.pose.yaw-village31::detail::road(v.cam,who,t-.05f).yaw,2*pi)));
            }
        }
    }
    int i=0;for(auto& a:stat){
        std::cout<<std::array<const char*,3>{"Town walkers","Parcel helper","Village31 free hands"}[i++]<<": "<<a.n
          <<" posed gloves; minimum lateral glove-to-clothed-body clearance "<<a.clearance<<" m; minimum shoulder drop/reach "<<a.down
          <<"; fore-aft / reach ["<<a.zmin<<", "<<a.zmax<<"]; sampled turn up to "<<a.angle*180/pi/.05f<<" deg/s\n";
    }
    for(auto& a:stat)if(a.n<800||a.clearance<.002f||a.down<.91f||a.zmin<-.124f||a.zmax>.201f||a.angle<.01f)return 1;
}catch(std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
