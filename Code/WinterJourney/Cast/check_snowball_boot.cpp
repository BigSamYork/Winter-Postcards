#include "cast.hpp"
#include <cstdint>
#include <fstream>
#include <iostream>
using namespace winter;
namespace {
struct Vertex {V p,n;float uv[2],w[4];uint8_t bone[4];};
static_assert(sizeof(Vertex)==52);
uint32_t word(std::ifstream& f){uint32_t n;f.read(reinterpret_cast<char*>(&n),4);return n;}
}
int main(){
    try{
        std::ifstream f("Build\\cast.pak",std::ios::binary);f.exceptions(std::ios::badbit|std::ios::failbit);
        char magic[8];f.read(magic,8);if(std::string(magic,8)!="WINTER01")return 1;
        for(uint32_t i=word(f);i;i--)f.seekg(word(f),std::ios::cur);
        if(word(f)<2)return 1;
        std::vector<Vertex> boots[2],body[2];
        for(int k=0;k<2;k++){
            f.seekg(228,std::ios::cur);
            for(uint32_t part=word(f);part;part--){
                auto nv=word(f),ni=word(f);f.seekg(12,std::ios::cur);
                std::vector<Vertex> mesh(nv);f.read(reinterpret_cast<char*>(mesh.data()),nv*sizeof(Vertex));
                std::vector<uint32_t> indices(ni);f.read(reinterpret_cast<char*>(indices.data()),ni*4);
                std::vector<bool> seen(nv);
                for(auto i:indices)if(!seen.at(i)){
                    seen[i]=true;body[k].push_back(mesh[i]);if(mesh[i].p.y<.14f)boots[k].push_back(mesh[i]);}
            }
            if(boots[k].empty())throw std::runtime_error("missing packed boot mesh");
        }
        float minGap=1,low=1,maxGround=0;int count=0;uint32_t worstSeed=0;int worstN=0,worstK=0;float worstT=0;Vertex worst{};
        for(uint32_t seed=0;seed<24;seed++){
            town::snow_game::Pitch p{{},1,town::hash(seed^0xd1b54a35u)};
            for(int n=0;n<8;n++){
                town::snow_game::Rally a(p,n);
                for(int i=0;i<270;i++)for(int k=0;k<2;k++){
                    auto r=a.player(k,i/60.f);float l=1,right=-1,ground=1;
                    for(const auto& v:boots[k]){
                        V q{};for(int h=0;h<4;h++)if(v.w[h]>0)q=q+r.pose.bones.at(v.bone[h])(v.p)*v.w[h];
                        if(v.p.x>0)l=std::min(l,q.x);else right=std::max(right,q.x);
                        ground=std::min(ground,q.y);
                        if(q.y<low){low=q.y;worst=v;worstSeed=seed;worstN=n;worstK=k;worstT=i/60.f;}
                    }
                    minGap=std::min(minGap,l-right);low=std::min(low,ground);maxGround=std::max(maxGround,ground);count++;
                }
            }
        }
        std::cout<<count<<" posed children, 24 seeds x 8 events x 60 Hz. Indexed packed verts below bind y=.14 m: "
                 <<boots[0].size()<<" / "<<boots[1].size()<<". Skinned boot lateral edge gap >= "<<minGap
                 <<" m; lowest skinned vertex per pose "<<low<<".."<<maxGround<<" m relative to snow.\n";
        std::cout<<"Lowest point: seed "<<worstSeed<<", turn "<<worstN<<", player "<<worstK<<", t "<<worstT<<"; bind xyz "
                 <<worst.p.x<<','<<worst.p.y<<','<<worst.p.z<<" bones/weights ";
        for(int i=0;i<4;i++)std::cout<<int(worst.bone[i])<<':'<<worst.w[i]<<' ';std::cout<<'\n';
        town::snow_game::Rally a({{},1,town::hash(worstSeed^0xd1b54a35u)},worstN);
        auto r=a.player(worstK,worstT);
        std::cout<<"Shooter "<<a.b.who<<" release "<<a.b.release<<" caught "<<a.b.caught<<" reaction "<<int(a.reaction)
            <<" root "<<r.pose.bones[0](town::joints[worstK][3]).y<<" soles relative to pelvis ";
        for(auto s:r.soles){auto p=r.local(s);std::cout<<p.x<<','<<p.z<<' ';}std::cout<<'\n';
        int seated=0;float seatLow=1,seatHigh=-1,allLow=1;Vertex lowest{};int badKid=0,badSlot=0;unsigned badSeed=0;
        auto point=[](const town::Rig& r,const Vertex& v){V q{};
            for(int h=0;h<4;h++)if(v.w[h]>0)q=q+r.pose.bones.at(v.bone[h])(v.p)*v.w[h];return q;};
        for(unsigned seed=0;seed<64;seed++)for(int n=0;n<12;n++){
            town::snow_game::Rally a({{},1,town::hash(seed^0xd1b54a35u)},n);int k=1-a.b.who;
            if(a.reaction!=town::snow_game::Response::Fall)continue;
            auto r=a.player(k,a.b.release+a.b.toMark+.45f);float seat=1;
            for(auto& v:body[k]){
                V pt=point(r,v);if(pt.y<allLow){allLow=pt.y;lowest=v;badKid=k;badSlot=n;badSeed=seed;}
                if(v.p.y>town::joints[k][0].y-.13f&&v.p.y<town::joints[k][0].y+.02f&&std::abs(v.p.x)<.11f)
                    seat=std::min(seat,pt.y);
            }
            ++seated;seatLow=std::min(seatLow,seat);seatHigh=std::max(seatHigh,seat);
        }
        std::cout<<seated<<" fully seated fall poses; lowest packed seat/trouser vertex "<<seatLow<<".."<<seatHigh
            <<" m; lowest whole-body vertex "<<allLow<<" m (child "<<badKid<<" seed "<<badSeed<<" turn "<<badSlot
            <<" bind "<<lowest.p.x<<","<<lowest.p.y<<","<<lowest.p.z<<" bone "<<int(lowest.bone[0])<<")\n";
        return minGap>.08f&&low>-.006f&&maxGround<.006f&&seated>15&&seatLow>-.01f&&seatHigh<.03f&&allLow>-.008f?0:1;
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
