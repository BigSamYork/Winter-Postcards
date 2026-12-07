#pragma once
#include "../../RibbonRink/render.hpp"

namespace winter::superior {
struct KnitVertex {
    rink::V p,n;float u,v,weights[4];uint8_t bones[4];
};
static_assert(sizeof(KnitVertex)==52);
struct Knit {
    std::vector<KnitVertex> v;std::vector<uint32_t> indices;
    void add(rink::V p,rink::V n,float u,float t){
        v.push_back({p,n,u,t,{1,0,0,0},{1,0,0,0}});
    }
    void strip(unsigned a,unsigned b,unsigned count){
        for(unsigned j=0;j<count-1;j++){
            indices.insert(indices.end(),{a+j,b+j,b+j+1,a+j,b+j+1,a+j+1});
        }
    }
};
inline Knit collar(bool child){
    using namespace rink;
    Knit knit;
    float y=child?.963f:1.524f, z=child?.016f:.034f;
    float sx=child?.083f:.118f, sz=child?.077f:.112f, height=child?.061f:.085f;
    constexpr int n=41,rows=9;
    for(int k=0;k<rows;k++){
        float u=k/float(rows-1);
        for(int j=0;j<n;j++){
            float a=2*pi*j/(n-1),f=1.09f-.20f*u+.04f*std::sin(u*3*pi+.57f*std::sin(a));
            float dip=.22f*std::sin(a)+.045f*std::cos(a*3+u);
            knit.add({sx*f*std::cos(a),y+height*(u-.5f-dip),z+sz*f*std::sin(a)},
                     unit({std::cos(a),.12f+.09f*std::sin(u*3*pi),std::sin(a)}),j/float(n-1),.60f*u);
        }
        if(k)knit.strip((k-1)*n,k*n,n);
    }
    unsigned first=unsigned(knit.v.size());constexpr int crossSection=7,segments=22;
    auto seam=[&](float t,float across){
        float x=(.52f-.92f*t+.16f*std::sin(5*t))*sx;
        float bend=std::sin(.5f*pi*t);
        float front=child?mix(.097f,.133f,bend):mix(.148f,.213f,bend);
        float yy=y-height*.17f-t*(child?.196f:.312f);
        return V{x+across*sx*.39f,yy+.0055f*across*t,front-.0065f*across*across+.0028f*std::cos(across*6+t*3)};
    };
    for(int k=0;k<segments;k++){
        float t=k/float(segments-1);
        for(int j=0;j<crossSection;j++){
            float u=j/float(crossSection-1);
            knit.add(seam(t,u*2-1),unit({(u-.5f)*.38f,-.19f,1}),u,t);
        }
        if(k)knit.strip(first+(k-1)*crossSection,first+k*crossSection,crossSection);
    }
    for(int j=0;j<9;j++){
        float u=(j+.5f)/9;V base=seam(1,u*2-1);unsigned start=unsigned(knit.v.size());
        for(int end=0;end<2;end++){
            float width=(child?.0022f:.0031f)*(1-.3f*end);
            V p=base+V{.0025f*std::sin(j*3.f),-(.015f+.005f*std::sin(float(j)))*end,.001f};
            for(int side:{-1,1})knit.add(p+V{side*width,0,0},{0,0,1},u,.91f);
        }
        knit.strip(start,start+2,2);
    }
    return knit;
}
template<class Library>
inline unsigned installScarves(rink::Renderer& renderer,Library& lib){
    using namespace rink;
    unsigned first=unsigned(lib.models.size());
    for(int child=0;child<2;child++){
        Knit knit=collar(child!=0);Part part;part.kind=2;part.detail=1;
        auto buffer=[&](auto& list,UINT bind,auto& out){
            D3D11_BUFFER_DESC b{};b.ByteWidth=UINT(sizeof(list[0])*list.size());
            b.BindFlags=bind;b.Usage=D3D11_USAGE_IMMUTABLE;D3D11_SUBRESOURCE_DATA data{};data.pSysMem=list.data();
            require(renderer.device->CreateBuffer(&b,&data,&out),"Superior scarf mesh");
        };
        buffer(knit.v,D3D11_BIND_VERTEX_BUFFER,part.vertices);
        buffer(knit.indices,D3D11_BIND_INDEX_BUFFER,part.indices);
        std::array<uint32_t,64*128> swatch{};
        for(int y=0;y<128;y++)for(int x=0;x<64;x++){
            int band=y%32;bool stripe=(band>=4&&band<7)||(band>=10&&band<14)||(band>=28&&band<30);
            V base=child?V{247,182,55}:V{79,170,170};
            if(stripe)base=child?V{103,40,47}:V{220,231,207};
            base=base*(.91f+.08f*std::cos((x+(y/3%2)*2)*pi*.44f)+.034f*std::sin(y*pi*.48f));
            auto c=[](float v){return uint32_t(std::clamp(v,0.f,255.f));};
            swatch[y*64+x]=c(base.x)|(c(base.y)<<8)|(c(base.z)<<16)|0xff000000u;
        }
        D3D11_TEXTURE2D_DESC desc{};desc.Width=64;desc.Height=128;desc.MipLevels=0;desc.ArraySize=1;desc.SampleDesc.Count=1;
        desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;desc.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
        desc.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
        ComPtr<ID3D11Texture2D> texture;require(renderer.device->CreateTexture2D(&desc,nullptr,&texture),"Superior handknit");
        renderer.ctx->UpdateSubresource(texture.Get(),0,nullptr,swatch.data(),64*4,0);
        ComPtr<ID3D11ShaderResourceView> view;require(renderer.device->CreateShaderResourceView(texture.Get(),nullptr,&view),"Superior scarf swatch");
        renderer.ctx->GenerateMips(view.Get());part.albedo=unsigned(lib.maps.size());lib.maps.push_back(view);
        part.count=unsigned(knit.indices.size());
        Actor accessory{};accessory.parts.push_back(std::move(part));lib.models.push_back(std::move(accessory));
    }
    return first;
}
}
