#define RINK_FESTIVE
#include "skating.hpp"
#include <cstring>
#include <fstream>
#include <iostream>
#include <vector>
using namespace rink;
struct Vertex {V p,n;float uv[2],w[4];uint8_t j[4];};
using Mesh=std::vector<Vertex>;
struct Blob {
    std::vector<char> data;size_t pos=0;
    explicit Blob(int){
        std::ifstream f("Build\\rink-festive.pak",std::ios::binary|std::ios::ate);
        f.exceptions(std::ios::failbit|std::ios::badbit);
        data.resize(size_t(f.tellg()));f.seekg(0);f.read(data.data(),data.size());
    }
    const char* take(size_t n){
        if(n>data.size()-pos)throw std::runtime_error("Truncated adult rink pack");
        auto p=data.data()+pos;pos+=n;return p;
    }
    unsigned u32(){unsigned n;memcpy(&n,take(4),4);return n;}
};
struct Renderer {struct Model {Bind bind;};std::array<Model,3> actors;};
V cloth(const Vertex& v,const Pose& p,int actor){
    V q{};for(int i=0;i<4;i++)q=q+p.bones[v.j[i]](v.p)*v.w[i];
    float u=sat((v.uv[1]-.035f)/.525f),h=u*(1-u);
    return q-p.bones[1].r.z*(16*(actor==1?.049f:actor==2?.027f:.026f)*h*h);
}
#include "scarf_checks.hpp"
int main(){try{
    Blob b(101);if(std::memcmp(b.take(8),"RINK2026",8))throw std::runtime_error("Unexpected adult art");
    auto maps=b.u32();for(unsigned i=0;i<maps;i++)b.take(b.u32());
    Renderer r;
    for(auto& actor:r.actors){
        memcpy(&actor.bind,b.take(sizeof(Bind)),sizeof(Bind));
        auto count=b.u32();for(unsigned i=0;i<count;i++){auto nv=b.u32(),ni=b.u32();b.take(12+52ull*nv+4ull*ni);}
    }
    measureCues(r,std::cout);checkScarf(r,std::cout);return 0;
}catch(std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
