#pragma once
#include "../Cast/cast.hpp"

namespace winter::superior {
inline constexpr Camera camera{359,960,3.24f};
inline float phase(double t,float period){return float(t-period*std::floor(t/period));}
inline float gate(float t,float a,float b,float c,float d){return ease((t-a)/(b-a))*(1-ease((t-c)/(d-c)));}

struct Loop {
    float cx,cz,rx,rz;
    std::array<float,129> distance{};
    Loop(float x,float z,float a,float b):cx(x),cz(z),rx(a),rz(b){
        V previous=point(0);
        for(unsigned i=1;i<distance.size();++i){
            V p=point(2*pi*i/128);distance[i]=distance[i-1]+len(p-previous);previous=p;
        }
    }
    V point(float a)const{return {cx+rx*std::cos(a),0,cz+rz*std::sin(a)};}
    float angle(double metres)const{
        float s=phase(metres,distance.back());
        auto i=std::min<size_t>(127,std::upper_bound(distance.begin(),distance.end(),s)-distance.begin()-1);
        return (i+(s-distance[i])/(distance[i+1]-distance[i]))*(2*pi/128);
    }
};
inline const Loop& lane(int i){
    static const Loop loops[]={{2.08f,-18.55f,7.53f,2.77f},{7.55f,-36.30f,12.58f,5.51f}};
    return loops[i/2];
}
struct Stroke {float cycle,rest,edge,duck;int foot;};
inline Stroke stroke(int i,double time,unsigned seed){
    float period=8.81f+.38f*i;
    double local=time+(shuffleKey(seed+81u*i)%135)*.071;
    auto leg=static_cast<int64_t>(std::floor(local/period));
    float cycle=phase(local,period);
    float duck=(i==0||i==2)?gate(phase(time+(i?18.4:0.)+(seed%5)*.51,33.8f),8.4f,10.05f,12.10f,13.85f):0;
    return {cycle,period,gate(cycle,2.78f,3.88f,period-.90f,period-.1f),
            duck,int((uint64_t(leg)+i)&1)};
}
inline float metreClock(int i,double time,unsigned seed,float velocity){
    // A little acceleration during the two power strokes and gradual speed
    // loss while coasting. The integral is continuous at the cycle seam.
    auto m=stroke(i,time,seed);
    float arg=2*pi*(m.cycle-1.42f)/m.rest;
    return float(-.14f*velocity*m.rest/(2*pi)*std::cos(arg));
}
inline unsigned model(int i,unsigned seed){
    if(i==0)return shuffleKey(seed^0xad12u)%3?town::Claudia:5u;
    return i==1?6u:i==2?0u:1u;
}
inline bool scarf(int i){return i==1||i==2;}
inline float runnerRatio(unsigned id,unsigned reference){
    return town::joints[id][2].y/town::joints[reference][2].y;
}
inline Draw body(int i,double time,uint32_t seed){
    const auto& ring=lane(i);
    const int direction=(shuffleKey(seed^(i/2+318u))&1)?1:-1;
    float speed=(i<2?1.64f:1.88f)*(1.f+float((seed>>4)%11)*.010f);
    float offset=float(shuffleKey(seed+817u*(i/2))%991)/991.f+(i%2)*.5f;
    double travelled=time*speed+metreClock(i,time,seed,speed);
    float a=ring.angle(travelled*direction+offset*ring.distance.back());
    V tangent={-ring.rx*std::sin(a)*direction,0,ring.rz*std::cos(a)*direction};
    float yaw=town::yawTo(tangent);
    unsigned id=model(i,seed),reference=id==6||id==1?1u:0u;
    float h=town::joints[id][2].y/1.53f;
    auto m=stroke(i,time,seed);
    V feet[2]={{.103f,0,.045f},{-.103f,0,-.045f}};
    float swing=0,load=0;
    for(int k=0;k<2;k++){
        int foot=k^m.foot;float side=foot?-1.f:1.f;
        float f=sat((m.cycle-.13f-k*1.35f)/1.31f);
        float extension=ease(f/.62f)*(1-ease((f-.62f)/.38f));
        float lift=std::sin(pi*sat((f-.60f)/.40f));
        feet[foot]=feet[foot]+V{side*.31f*extension,.136f*lift,-.247f*extension};
        swing+=side*extension;load+=extension;
    }
    int free=m.foot;float side=free?-1.f:1.f;
    feet[free]=mix(feet[free],V{side*.149f,.091f,-.218f},m.edge);
    feet[1-free]=mix(feet[1-free],V{-side*.034f,0,.108f},m.edge);
    // Shoot-the-duck: bring both blades in before transferring the whole
    // load to the left blade. Then sit on the bent knee, free boot forward.
    // A change of stroke foot during the hold must not change the support.
    float transfer=ease(m.duck/.34f),extend=ease((m.duck-.33f)/.67f);
    feet[0]=mix(feet[0],{.057f,0,.030f},transfer);
    feet[1]=mix(feet[1],{-.080f,0,.085f},transfer);
    feet[1]=mix(feet[1],{-.115f,.135f,.615f},extend);
    for(auto& foot:feet)foot=foot*h;
    V p=ring.point(a);p.y=.0380f*runnerRatio(id,reference);
    town::Rig r(id,p,yaw);
    float curvature=ring.rx*ring.rz/std::pow(len(tangent),3.f);
    float bank=float(direction)*std::min(3.2f,speed*speed*curvature/.1667f);
    float balance=(1-m.duck)*(bank+.87f*swing+side*.52f*m.edge);
    float squat=h*(.063f+.069f*load+.398f*m.duck);
    float lean=.13f+.072f*load+.31f*m.duck;
    r.begin(feet[0],feet[1],squat,lean,-.093f*swing,.12f*direction-.08f*swing,
            .026f+.13f*m.duck,balance);
    for(int k=0;k<2;k++){
        float hand=k?-1.f:1.f;
        V sh=r.shoulder(k);
        V carry={hand*(.255f+.084f*m.edge)+.045f*swing,-.340f+.075f*hand*swing,
                 .111f-.178f*hand*swing};
        if(i==2){carry.x*=1.24f;carry.y+=.10f;}
        if(i==1){carry.x*=.8f;carry.y-=.036f;}
        V palms=mix(carry,{hand*.134f,-.078f,.491f},m.duck);
        r.palm(k,sh+palms*h);
    }
    Draw d;d.model=id;d.pose=r.pose;return d;
}
inline Draw runners(const Draw& d){
    unsigned ref=d.model==1||d.model==6?1u:0u;
    float fit=runnerRatio(d.model,ref);
    Draw blade=d;blade.model=19+ref;blade.scale*=fit;
    for(int k=0;k<2;k++){
        int f=5+6*k;
        blade.pose.bones[f]=attach(town::joints[ref][17+k],
            d.pose.bones[f](town::joints[d.model][17+k])*(1/fit),d.pose.bones[f].r);
    }
    return blade;
}
inline Draw wool(const Draw& d,int i,unsigned firstScarf){
    Draw cloth=d;cloth.model=firstScarf+unsigned(i==2);
    return cloth;
}
inline void perform(const Scene& scene,std::vector<Draw>& out,unsigned firstScarf){
    for(int i=0;i<4;i++){
        auto d=body(i,scene.time,scene.seed);
        out.push_back(d);out.push_back(runners(d));
        if(scarf(i))out.push_back(wool(d,i,firstScarf));
    }
}
}
