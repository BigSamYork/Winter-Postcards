#pragma once
#include "hill.hpp"
#ifdef WP_METAL
#include "../../../macos/engine/MetalCommands.hpp"
#else
#include <d3d11.h>
#include <wrl/client.h>
#endif

namespace winter::sled_hill {
struct Mark {float x,z,cosYaw,sinYaw,halfLength,scale,pressure,kind;};
struct Batch {
    float focal,horizon,eye,count;
    uint32_t cells[128][4];
    Mark marks[128];
};
static_assert(sizeof(Batch)==6160);
inline void stamp(Batch& b,Camera cam,V p,V along,float half,float size,float exposure,int kind){
    if(exposure<=0)return;
    V side{along.z,0,-along.x};
    float x0=1280,x1=0,y0=600,y1=0;
    for(float a:{-1.f,1.f})for(float h:{-1.f,1.f}){
        V v=cam.project(p+along*(a*(half+(kind?.125f:.032f)*size))+side*(h*(kind?.082f:.325f)*size));
        x0=std::min(x0,v.x-2);x1=std::max(x1,v.x+2);
        y0=std::min(y0,v.y-2);y1=std::max(y1,v.y+2);
    }
    if(x1<0||x0>=1280||y1<0||y0>=600)return;
    unsigned n=unsigned(b.count);
    if(n>=128)throw std::runtime_error("Sled hill strike budget");
    b.marks[n]={p.x,p.z,along.z,along.x,half,size,exposure,float(kind)};
    for(int y=std::clamp(int(y0/75),0,7);y<=std::clamp(int(y1/75),0,7);y++)
        for(int x=std::clamp(int(x0/80),0,15);x<=std::clamp(int(x1/80),0,15);x++)
            b.cells[16*y+x][n/32]|=1u<<(n%32);
    b.count++;
}
inline Batch batch(const Scene& s){
    Batch b{};if(!active(s)||s.time<=0)return b;
    auto cam=s.cam;b.focal=cam.focal;b.horizon=cam.horizon;b.eye=cam.eye;
    for(int lane=0;lane<2;lane++){
        constexpr double life=8.5,dt=.32;
        auto sample=[&](double t){return lane?rear(s,rearClock(s,t)):front(s,frontClock(s,t));};
        auto segment=[&](V a,V end,float size,float age){
            V d=end-a;float span=len(d);
            if(span<.001f||span>2.9f)return; // stationary stroke or the off-picture wrap
            stamp(b,cam,(a+end)*.5f,d*(1/span),span*.5f,size,1-beat(age,3.f,float(life)),0);
        };
        // Sweep the trailing edge of the two steel skegs, then add the
        // current steel contact patch out to its front. Nothing is drawn in
        // front of the runner, and a card cut cannot import the previous lap.
        double t=std::max(0.,s.time-life);auto last=sample(t);
        while(t<s.time){
            double next=std::min(s.time,(std::floor(t/dt+1e-8)+1)*dt);auto f=sample(next);
            segment(last.point({0,0,-.78f}),f.point({0,0,-.78f}),f.scale,float(s.time-next));
            last=f;t=next;
        }
        segment(last.point({0,0,-.78f}),last.point({0,0,.44f}),last.scale,0);
    }
    for(int who=0;who<2;who++){
        constexpr float life=6.4f;
        Clock c=frontClock(s,s.time);
        // Jog strikes use the local approach clock of this pass;
        // the marshal uses the card clock. Never project a deck boot as snow.
        double origin=who?0.:s.time-c.t;
        double end=s.time-origin,begin=std::max(0.,s.time-life-origin);
        if(!who&&(!c.jog||begin>stop))continue;
        double step=who?marshalStride:jogStride,stance=.58*step;
        for(int foot=0;foot<2;foot++){
            double off=.5*foot;
            auto first=int64_t(std::ceil((begin-stance)/step+off)),last=int64_t(std::floor(end/step+off));
            for(auto n=first;n<=last;n++){
                double touch=(n-off)*step,lift=touch+(who?stance:step*jogHold(float(touch)));
                double start=std::max(touch,0.);
                if(start>=end||start>=lift||(!who&&start>stop))continue;
                float tm=float(std::min({start+.00025,end,(start+lift)*.5}));
                auto r=who?marshal(s,tm):claudia(s,{tm,true},front(s,{tm,true}));
                auto sole=r.soles[foot];if(std::abs(sole.y)>.0004f*r.scale)continue;
                float age=float(std::max(0.,end-lift));float load=beat(float(end-start),0,.055f)*(1-beat(age,2.7f,life));
                V look=ry(r.pose.yaw)(r.pose.bones[5+6*foot].r.z);look.y=0;
                stamp(b,cam,sole,unit(look),0,r.scale,load,who?2:1);
            }
        }
    }
    return b;
}
struct SnowBuffer {
    Microsoft::WRL::ComPtr<ID3D11Buffer> buffer;
    void create(ID3D11Device* dev){
        D3D11_BUFFER_DESC d{};d.ByteWidth=sizeof(Batch);d.Usage=D3D11_USAGE_DYNAMIC;
        d.BindFlags=D3D11_BIND_CONSTANT_BUFFER;d.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        if(FAILED(dev->CreateBuffer(&d,nullptr,&buffer)))throw std::runtime_error("Create sled hill snow");
    }
    void bind(ID3D11DeviceContext* ctx,const Scene& s)const{
        if(!active(s)||s.time<=0){
            ID3D11Buffer* none=nullptr;ctx->PSSetConstantBuffers(4,1,&none);return;
        }
        auto data=batch(s);D3D11_MAPPED_SUBRESOURCE m{};
        if(FAILED(ctx->Map(buffer.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&m)))throw std::runtime_error("Map sled hill snow");
        *static_cast<Batch*>(m.pData)=data;ctx->Unmap(buffer.Get(),0);ctx->PSSetConstantBuffers(4,1,buffer.GetAddressOf());
    }
};
}
