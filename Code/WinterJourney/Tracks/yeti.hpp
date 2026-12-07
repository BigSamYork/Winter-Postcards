#pragma once
#ifdef WP_METAL
#include "../../../macos/engine/MetalCommands.hpp"
#else
#include <d3d11.h>
#include <wrl/client.h>
#endif
#include "../Wildlife/wildlife.hpp"
#include "layout.h"

namespace winter::snow_tracks {
struct SoleStamp {
    float x,z,cosYaw,sinYaw;
    float invScale,side,wall,pack;
};
struct YetiBatch {
    float focal,horizon,eye,count;
    uint32_t cells[128][2];
    SoleStamp stamp[64];
};
static_assert(sizeof(YetiBatch)==3088);

// Stateless reconstruction at discrete footfalls. No frame-delta integration,
// shared scene history, GPU gait evaluation, or interpolation over a swing.
inline YetiBatch yetiBatch(const Scene& scene,bool workshopFinale,double calledEnd=1e10,V shift={},float scale=1){
    YetiBatch batch{};batch.focal=scene.cam.focal;batch.horizon=scene.cam.horizon;batch.eye=scene.cam.eye;
    bool crown=workshopFinale&&scene.story==Story::Elves&&scene.plate==22;
    if(!crown && !(scene.story==Story::Yeti&&fauna::groundLane(scene.plate).right>0))return batch;
    double begin=crown?163.:0.,now=scene.time;
    double cutoff=crown?186.8:calledEnd;
    if(now<=begin || now>=cutoff+32)return batch;
    fauna::Actor actor=fauna::actor(scene,fauna::groundLane(scene.plate),fauna::Walker,0);
    if(crown){
        // Get the guest's actual show scale. The cap is just before the star-only frame.
        Scene probe=scene;probe.time=std::min(now,186.799);
        std::vector<Draw> guest;yetiTopper(probe,guest);
        if(guest.empty()||guest.front().model!=fauna::Walker)return batch;
        actor.scale=guest.front().scale;
    }
    double end=std::min(now,cutoff),per=fauna::period(actor);
    double stance=fauna::duty(actor)*per;
    for(int k=0;k<2;k++){
        double offset=fauna::onset(actor,k);
        int n0=int(std::ceil((std::max(begin,now-32.)-stance)/per+offset));
        int n1=int(std::floor(end/per+offset));
        for(int n=n0;n<=n1;n++){
            double t=(n-offset)*per,start=std::max(begin,t),leave=std::min(cutoff,t+stance);
            if(leave<=start||start>=now)continue;
            double probe=std::min({now,start+.0002,(start+leave)*.5});
            auto sole=fauna::step(scene,actor,k,probe);
            if(std::abs(sole.sole.y)>.0001f || sole.swing>.002f)continue;
            float yaw=scene.plate==29&&!scene.meadowCourt?sole.yaw:fauna::route(scene,actor,probe).yaw;
            float age=float(std::max(0.,now-leave)),ramp=ease(float(now-start)/.065f)*(1-ease((age-25)/7));
            if(ramp<=0)continue;
            V center=sole.sole*scale+shift;float size=actor.scale*scale;
            SoleStamp m{center.x,center.z,std::cos(yaw),std::sin(yaw),1/size,k?-1.f:1.f,
                ramp*(.36f+.64f*std::exp2(-age/7.5f)),ramp*(.36f+.64f*std::exp2(-age/15.f))};
            int index=int(batch.count);
            for(int i=0;i<index;++i){auto& old=batch.stamp[i];
                if(old.side==m.side && std::abs(old.x-m.x)+std::abs(old.z-m.z)<.0001f &&
                   std::abs(old.cosYaw-m.cosYaw)+std::abs(old.sinYaw-m.sinYaw)<.001f){
                    old.wall=std::max(old.wall,m.wall);old.pack=std::max(old.pack,m.pack);index=-1;break;
                }
            }
            if(index<0)continue;
            float x0=1e6f,y0=1e6f,x1=-1e6f,y1=-1e6f;
            for(float x:{-.17f,.17f})for(float z:{-.16f,.36f}){
                auto p=scene.cam.project(center+ry(yaw)(V{x,0,z}*size));
                x0=std::min(x0,p.x);x1=std::max(x1,p.x);y0=std::min(y0,p.y);y1=std::max(y1,p.y);
            }
            if(x1<0||y1<0||x0>=SNOW_W||y0>=SNOW_H)continue;
            if(index>=64)throw std::runtime_error("Increase Yeti contact buffer for new cadence");
            batch.stamp[index]=m;batch.count+=1;
            for(int y=std::clamp(int(y0/75),0,7);y<=std::clamp(int(y1/75),0,7);y++)
                for(int x=std::clamp(int(x0/80),0,15);x<=std::clamp(int(x1/80),0,15);x++)
                    batch.cells[16*y+x][index/32]|=1u<<(index%32);
        }
    }
    return batch;
}
struct YetiBuffer {
    Microsoft::WRL::ComPtr<ID3D11Buffer> buffer;
    void create(ID3D11Device* dev){
        D3D11_BUFFER_DESC d{};d.ByteWidth=sizeof(YetiBatch);d.Usage=D3D11_USAGE_DYNAMIC;
        d.BindFlags=D3D11_BIND_CONSTANT_BUFFER;d.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        if(FAILED(dev->CreateBuffer(&d,nullptr,&buffer)))throw std::runtime_error("Create Yeti contact buffer");
    }
    void bind(ID3D11DeviceContext* ctx,const Scene& s,bool workshopFinale,double calledEnd=1e10,V shift={},float scale=1)const{
        auto batch=yetiBatch(s,workshopFinale,calledEnd,shift,scale);
        D3D11_MAPPED_SUBRESOURCE m{};
        if(FAILED(ctx->Map(buffer.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&m)))throw std::runtime_error("Map Yeti contacts");
        *static_cast<YetiBatch*>(m.pData)=batch;
        ctx->Unmap(buffer.Get(),0);ctx->PSSetConstantBuffers(2,1,buffer.GetAddressOf());
    }
};
}
