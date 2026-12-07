#pragma once
#include "../../RibbonRink/render.hpp"
#include "performance.hpp"

namespace winter::depot {
namespace detail {
struct Vertex {V pos,normal;float u,v,weight[4];uint8_t bones[4];};
static_assert(sizeof(Vertex)==52);
enum Pigment {Spruce,Brass,Ruby,Honey,Teal,Ivory,RedLamp,GoldLamp,GreenLamp};
inline constexpr uint8_t rgb[][3]={{39,58,50},{178,137,69},{178,44,55},{211,149,49},{42,127,127},{193,202,198},
                                    {255,114,80},{255,210,113},{109,233,193}};
struct Surface{
    unsigned kind;std::vector<Vertex> vs;std::vector<uint32_t> ix;
    void rings(unsigned bone,int pig,const std::vector<V>& profile,int sides,bool axial=false){
        unsigned base=unsigned(vs.size());
        for(unsigned k=0;k<profile.size();k++){
            V r=profile[k],a=profile[k?k-1:k],b=profile[std::min(size_t(k+1),profile.size()-1)];
            for(int j=0;j<sides;j++){
                float angle=2*pi*j/sides,c=std::cos(angle),s=std::sin(angle);
                V p{r.x*c,r.y,r.x*s},n=unit({c*(b.y-a.y),a.x-b.x,s*(b.y-a.y)});
                if(axial){p={p.y,p.x,p.z};n={n.y,n.x,n.z};}
                Vertex v{p,n,(pig+.5f)/9,.5f,{1,0,0,0},{uint8_t(bone),0,0,0}};vs.push_back(v);
                if(k){unsigned i=base+(k-1)*sides+j,k0=base+(k-1)*sides+(j+1)%sides;
                    ix.insert(ix.end(),{i,k0,i+sides,i+sides,k0,k0+sides});}
            }
        }
    }
    Part upload(ID3D11Device* device,unsigned texture) const{
        auto buffer=[&](UINT type,const void* p,size_t bytes){
            D3D11_BUFFER_DESC d{};d.Usage=D3D11_USAGE_IMMUTABLE;d.BindFlags=type;d.ByteWidth=UINT(bytes);
            D3D11_SUBRESOURCE_DATA init{};init.pSysMem=p;ComPtr<ID3D11Buffer> b;
            require(device->CreateBuffer(&d,&init,&b),"Depot decorations");return b;
        };
        Part p;p.count=UINT(ix.size());p.detail=1;p.kind=kind;p.albedo=texture;
        p.vertices=buffer(D3D11_BIND_VERTEX_BUFFER,vs.data(),vs.size()*sizeof(Vertex));
        p.indices=buffer(D3D11_BIND_INDEX_BUFFER,ix.data(),ix.size()*sizeof(uint32_t));return p;
    }
};
}
inline void mount(ID3D11Device* device,std::vector<Actor>& models,std::vector<ComPtr<ID3D11ShaderResourceView>>& maps){
    using namespace detail;
    if(models.size()!=cableModel||maps.size()<2)throw std::runtime_error("Mismatched depot/village art");
    // Broad constant-color cells: anisotropic samples stay well inside their
    // own pigment. Glass and lamp sections take the native reflective and
    // emissive journey passes respectively; no billboard or additive overlay.
    uint8_t pixels[9*8][4];
    for(int i=0;i<9*8;i++){std::copy(rgb[i/8],rgb[i/8]+3,pixels[i]);pixels[i][3]=255;}
    D3D11_TEXTURE2D_DESC desc{};desc.Width=9*8;desc.Height=desc.ArraySize=desc.MipLevels=desc.SampleDesc.Count=1;
    desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA init{};init.pSysMem=pixels;init.SysMemPitch=sizeof(pixels);
    ComPtr<ID3D11Texture2D> tex;ComPtr<ID3D11ShaderResourceView> view;
    require(device->CreateTexture2D(&desc,&init,&tex),"Depot pigments");
    require(device->CreateShaderResourceView(tex.Get(),nullptr,&view),"Depot palette");
    const unsigned palette=unsigned(maps.size());maps.push_back(view);
    Surface cord{0},sockets{0},lit{6},metal{5},blown{8};
    for(int i=0;i<16;i++)cord.rings(i,Spruce,{{.013f,0,0},{.013f,1,0}},7,true);
    for(int i=0;i<lamps;i++){
        sockets.rings(i,Spruce,{{.017f,-.044f,0},{.020f,-.028f,0},{.018f,-.010f,0},{.008f,.002f,0}},9);
        lit.rings(i,RedLamp+i%3,{{.002f,-.112f,0},{.017f,-.092f,0},{.026f,-.070f,0},{.025f,-.056f,0},{.014f,-.043f,0}},12);
    }
    for(int i=0;i<drops;i++){
        metal.rings(i,Brass,{{.014f,-.054f,0},{.024f,-.044f,0},{.020f,-.030f,0},{.006f,-.026f,0},{.006f,0,0}},12);
        float rad=(i%2)?.067f:.081f,h=(i%2)?.20f:.16f;
        std::vector<V> profile;for(int j=0;j<=16;j++){float f=float(j)/16;
            profile.push_back({std::max(.001f,std::sin(pi*f)*rad*(i%2?.54f+.8f*f:1.f)),-.045f-h*(1-f),0});}
        blown.rings(i,Ruby+i,profile,24);
        std::vector<V> band;
        for(float f:{.465f,.485f,.50f})band.push_back({.001f+std::sin(pi*f)*rad*(i%2?.54f+.8f*f:1.f),-.045f-h*(1-f),0});
        metal.rings(i,Brass,band,24);
    }
    auto add=[&](std::initializer_list<Surface*> sections){Actor a{};for(auto* p:sections)a.parts.push_back(p->upload(device,palette));models.push_back(std::move(a));};
    add({&cord});add({&sockets,&lit});add({&blown,&metal});
}
}
