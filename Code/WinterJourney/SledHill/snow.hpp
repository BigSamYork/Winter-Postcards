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
        auto sample=[&](double t){return lane?rear(s,rearClock(s,t).t):front(s,frontClock(s,t).t);};
        auto segment=[&](Frame a,Frame end,float age){
            V axis=ry(end.yaw)({0,0,1});
            float travel=dot(end.at-a.at,axis);
            if(lane&&travel<-.001f)return; // Far lane wraps entirely outside the picture.
            float tail=std::min(travel,0.f)-.78f*a.scale,nose=std::max(travel,0.f)+.44f*a.scale;
            stamp(b,cam,a.at+axis*(.5f*(tail+nose)),axis,.5f*(nose-tail),a.scale,1-beat(age,3.f,float(life)),0);
        };
        // Union of the actual steel patches, including reverse travel and
        // stationary load. There are no contacts from before the card cut.
        double t=std::max(0.,s.time-life);auto last=sample(t);
        while(t<s.time){
            double next=std::min(s.time,(std::floor(t/dt+1e-8)+1)*dt);auto f=sample(next);
            segment(last,f,float(s.time-next));
            last=f;t=next;
        }
    }
    for(int who=0;who<3;who++){
        constexpr float life=6.4f;
        Clock c=frontClock(s,s.time);
        // Walk/dismount and jog use this sled's local gait; the steward's
        // footprints use the uninterrupted card clock. The lap seam is offstage.
        double origin=who==2?0.:s.time-c.t;
        double end=s.time-origin,begin=std::max(0.,s.time-life)-origin;
        double step=who==2?marshalStride:who?walkStride:jogStride,stance=.60*step;
        if(!who&&!jog(s,c))continue;
        for(int foot=0;foot<2;foot++){
            double lo=std::max(begin,who==1?double(brakeEnd+(foot?.96f:off-brakeEnd)):0.);
            double hi=std::min(end,who?end:double(mount+(foot?.90f:0)));
            if(lo>hi)continue;
            double footPhase=.5*foot;
            auto first=int64_t(std::ceil((lo-stance)/step+footPhase)),last=int64_t(std::floor(hi/step+footPhase));
            for(auto n=first;n<=last;n++){
                double touch=(n-footPhase)*step,lift=touch+step*(who?.58:jogHold(float(touch)));
                double start=std::max(touch,lo);
                if(start>=end||start>=lift||start>hi)continue;
                float tm=float(std::min({start+.00025,end,(start+lift)*.5}));
                auto r=who==2?marshal(s,tm):foreground(s,{tm,c.lap});
                auto sole=r.soles[foot];if(std::abs(sole.y)>.0004f*r.scale)continue;
                float age=float(std::max(0.,end-std::min(lift,hi)));float load=beat(float(end-start),0,.055f)*(1-beat(age,2.7f,life));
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
