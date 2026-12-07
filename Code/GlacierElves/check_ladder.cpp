#include "work.hpp"
#include <fstream>
#include <iostream>
#include <vector>
using namespace workshop;
struct Vertex {V p,n;float uv[2],w[4];uint8_t b[4];};
struct Model {Bind bind;std::vector<Vertex> vertices;};
std::array<Model,2> models(){
    std::ifstream f("Build\\workshop.pak",std::ios::binary);f.exceptions(std::ios::failbit|std::ios::badbit);
    auto rd=[&](auto* p,size_t n){f.read((char*)p,n*sizeof(*p));};auto u=[&](){uint32_t n;rd(&n,1);return n;};
    f.seekg(8);for(unsigned n=u();n--;){auto bytes=u();f.seekg(bytes,std::ios::cur);}
    std::array<Model,2> ret;
    for(auto& m:ret){rd(m.bind.data(),19);for(unsigned n=u();n--;){
        unsigned nv=u(),ni=u();u();u();u();std::vector<Vertex> v(nv);rd(v.data(),nv);f.seekg(ni*4,std::ios::cur);
        for(auto& vert:v){int b=vert.b[0];if(b<=5||(b>=9&&b<=11))m.vertices.push_back(vert);}
    }}
    return ret;
}
int main(){
    auto cast=models();int bad=0;float worst=0,hookErr=0,carryErr=0,errors[14]{};int lastBin=-1;
    for(int frame=0;frame<=186*60;frame++){
        float t=frame/60.f;auto l=ladder(t);
        for(int who=0;who<2;who++){
            auto& m=cast[who];auto e=elf(m.bind,t,who,transferGrip(l));
            if(e.active>=0&&t-schedule[e.active]>=2.48&&t-schedule[e.active]<3.17){
                errors[e.active]=std::max(errors[e.active],e.reachError);hookErr=std::max(hookErr,e.reachError);}
            if((t>=70&&t<=89)||t>=164)for(int k=0;k<2;k++)
                carryErr=std::max(carryErr,len(e.hands[k]-l.at(k?.67f:.89f,who?-.15f:.15f,.01f)));
            Rot turn=ry(e.pose.yaw);V base=e.pose.world-tree-l.pose.offset;
            float peak=0;int limb=-1;V point{};
            for(auto& v:m.vertices){
                V p{};for(int k=0;k<4;k++)if(v.w[k])p=p+e.pose.bones[v.b[k]](v.p)*v.w[k];
                p=base+turn(p);V q{dot(p,l.pose.r.x),dot(p,l.pose.r.y),dot(p,l.pose.r.z)};
                if(std::abs(q.z)>.027f||std::abs(q.x)>.178f||q.y<.001f||q.y>length-.06f)continue;
                float depth=.023f-.007f*q.y/length-std::hypot(std::abs(q.x)-.15f,q.z);
                int r=int(std::round(q.y/rung));
                if(r>=1&&r<=11&&std::abs(q.x)<.16f)depth=std::max(depth,.014f-std::hypot(q.y-r*rung,q.z));
                if(depth>peak){peak=depth;limb=v.b[0];point=q;}
            }
            if(peak>.0025f){
                bad++;if(int(t)*2+who!=lastBin){
                    std::cout<<"contact "<<t<<" elf "<<who<<" joint "<<limb<<" xyz "<<point.x<<" "<<point.y<<" "<<point.z<<" penetration "<<peak<<"\n";lastBin=int(t)*2+who;
                }
            }
            worst=std::max(worst,peak);
        }
    }
    for(int k=0;k<14;k++)std::cout<<"Hook "<<k<<": "<<errors[k]<<" m\n";
    std::cout<<"At 60 Hz, boot/leg/body frames >2.5mm inside ladder: "<<bad<<", worst penetration "<<worst<<" m; ornament hand error "<<hookErr<<" m; carry grip error "<<carryErr<<" m.\n";
    return bad||hookErr>.012f||carryErr>.012f;
}
