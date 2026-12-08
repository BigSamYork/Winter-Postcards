#pragma once
#ifdef WP_METAL
#include "../../../macos/engine/MetalCommands.hpp"
#else
#include <d3d11.h>
#include <wrl/client.h>
#endif
#include "../Cast/cast.hpp"

namespace winter::snow_tracks {
struct KidStamp {float x,z,cosYaw,sinYaw,invScale,boot,side,pressure;};
struct KidBatch {
    float focal,horizon,eye,count;
    uint32_t cells[128][2]; // 16 x 8, 64 strikes addressable per tile
    KidStamp stamps[64];
};
static_assert(sizeof(KidBatch)==3088);
inline KidBatch snowballBatch(const Scene& scene){
    using namespace town::snow_game;
    KidBatch b{};auto patch=activeCourt(scene);
    if(!patch||scene.time<=0)return b;
    const Pitch g=pitch(scene,*patch);const auto& cam=scene.cam;
    b.focal=cam.focal;b.horizon=cam.horizon;b.eye=cam.eye;
    const double now=offset(scene)+scene.time,begin=g.yard?0.:offset(scene),life=5.5;
    if(now<=begin)return b;
    int64_t slot=int64_t(std::floor(now/exchange));Rally current(g,slot);
    for(int k=0;k<2;k++){
        double step=current.feet[k].step,stance=.56*step;
        for(int foot=0;foot<2;foot++){
            double phase0=current.feet[k].epoch+.5*foot;
            int64_t i0=int64_t(std::ceil((std::max(begin,now-life)-stance)/step+phase0));
            int64_t i1=int64_t(std::floor(now/step+phase0));
            for(int64_t i=i0;i<=i1;i++){
                double touch=(i-phase0)*step,start=std::max(begin,touch),lift=touch+stance;
                if(start>=now||start>=lift)continue;
                double sample=std::min({now,start+.00025,(start+lift)*.5});
                int64_t n=int64_t(std::floor(sample/exchange));float t=float(sample-n*double(exchange));
                // Read back the contact and boot basis *after* leg IK, even
                // on a fall. A desired step or pelvis offset is not a print.
                auto planted=n==slot?current.player(k,t):Rally(g,n).player(k,t);
                V sole=planted.soles[foot],axis=ry(planted.pose.yaw)(planted.pose.bones[5+6*foot].r.z);
                if(std::abs(sole.y)>.0001f*g.size)continue;
                float age=float(std::max(0.,now-lift));
                float weight=ease(float(now-start)/.06f)*(1-ease((age-3.f)/float(life-3.)));
                if(weight<=0)continue;
                KidStamp m{sole.x,sole.z,axis.z,axis.x,1/planted.scale,float(k),foot?-1.f:1.f,
                    weight*(1-.35f*sat(age/3.f))};
                // World corners enclose both packed soles; pad one destination
                // pixel for the shader's reconstruction of distant subpixel boots.
                float x0=1280,y0=600,x1=0,y1=0;
                for(float x:{-.060f,.060f})for(float z:{-.113f,.108f}){
                    auto q=cam.project(sole+V{x*axis.z+z*axis.x,0,-x*axis.x+z*axis.z}*planted.scale);
                    x0=std::min(q.x-2,x0);x1=std::max(q.x+2,x1);
                    y0=std::min(q.y-2,y0);y1=std::max(q.y+2,y1);
                }
                if(x1<0||y1<0||x0>=1280||y0>=600)continue;
                unsigned index=unsigned(b.count);
                if(index>=64)throw std::runtime_error("Snowball boot buffer cadence exceeded");
                b.stamps[index]=m;b.count+=1;
                for(int y=std::clamp(int(y0/75),0,7);y<=std::clamp(int(y1/75),0,7);y++)
                    for(int x=std::clamp(int(x0/80),0,15);x<=std::clamp(int(x1/80),0,15);x++)
                        b.cells[16*y+x][index/32]|=1u<<(index%32);
            }
        }
    }
    return b;
}
struct SnowballBuffer {
    Microsoft::WRL::ComPtr<ID3D11Buffer> buffer;
    void create(ID3D11Device* dev){
        D3D11_BUFFER_DESC d{};d.ByteWidth=sizeof(KidBatch);d.Usage=D3D11_USAGE_DYNAMIC;
        d.BindFlags=D3D11_BIND_CONSTANT_BUFFER;d.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        if(FAILED(dev->CreateBuffer(&d,nullptr,&buffer)))throw std::runtime_error("Create snowball boot buffer");
    }
    void bind(ID3D11DeviceContext* ctx,const Scene& s)const{
        if(!town::snow_game::activeCourt(s)||s.time<=0){
            ID3D11Buffer* none=nullptr;ctx->PSSetConstantBuffers(3,1,&none);return;
        }
        auto batch=snowballBatch(s);D3D11_MAPPED_SUBRESOURCE m{};
        if(FAILED(ctx->Map(buffer.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&m)))throw std::runtime_error("Map snowball boots");
        *static_cast<KidBatch*>(m.pData)=batch;ctx->Unmap(buffer.Get(),0);
        ctx->PSSetConstantBuffers(3,1,buffer.GetAddressOf());
    }
};
}
