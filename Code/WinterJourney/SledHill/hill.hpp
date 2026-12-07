#pragma once
#include "../Village/village.hpp"
#include "../Cast/cast.hpp"

namespace winter::sled_hill {
namespace vp=village_pose;
namespace va=village_art;
inline bool active(const Scene& s){return s.story==Story::Sled&&s.plate==26&&!s.crossing;}
inline float beat(float t,float a,float b){return ease((t-a)/(b-a));}
struct Frame {
    V at;float yaw,scale;
    V point(V p)const{return at+ry(yaw)(p*scale);} // Rider axes: across, up, forward.
};
inline Frame route(const Scene& s,int lane,float u){
    auto ground=[&](float v){
        float x=lane?mix(1490.f,-220.f,v):mix(1520.f,-250.f,v);
        float y=lane?438+9*v+2.6f*std::sin(pi*v):541+40*v+4.4f*std::sin(pi*v);
        return s.cam.ground(x,y);
    };
    return {ground(u),town::yawTo(ground(u+.0005f)-ground(u-.0005f)),lane?.67f:.94f};
}
constexpr float frontPeriod=17.8f,rearPeriod=22.4f,stop=3.55f,board=5.50f;
constexpr float jogStride=.79f,marshalStride=1.07f;
struct Clock {float t;bool jog;};
inline Clock frontClock(const Scene& s,double at){
    double lap=std::floor(at/frontPeriod);
    return {float(at-lap*frontPeriod),((int64_t(lap)+int(s.seed&1))&1)==0};
}
inline float rearClock(const Scene& s,double at){return vp::phase(at+3.1+(s.seed%5)*.81,rearPeriod);}
inline Frame front(const Scene& s,Clock c){
    float u;
    if(c.jog){
        // The gliding sled slows beside its runner; both are stationary through boarding.
        float end=1-sat(c.t/stop),v=sat((c.t-board)/9.35f);
        u=.282f*(1-end*end)+.718f*v*v*(2-v);
    }else{
        float v=sat((c.t-.28f)/13.1f);u=v*(.64f+.36f*v);
    }
    return route(s,0,u);
}
inline Frame rear(const Scene& s,float t){
    float a=1-sat(t/4.55f),b=sat((t-6.75f)/8.8f);
    return route(s,1,.415f*(1-a*a)+.585f*b*b*(2-b));
}
inline town::Path jogging(const Scene& s,float t){
    auto f=front(s,{std::clamp(t,0.f,stop),true});
    return {f.point({.61f,0,-.045f}),f.yaw};
}
inline float jogHold(float touch){return mix(.39f,.58f,beat(touch,1.95f,stop-.24f));}
inline V jogSole(const Scene& s,float t,int k,float size){
    float cycle=t/jogStride+.5f*k,phase=cycle-std::floor(cycle);
    float touch=t-phase*jogStride;
    auto strike=[&](float at){
        auto p=jogging(s,at+.50f*jogHold(at)*jogStride);
        return p.p+ry(p.yaw)({(k?-.134f:.134f)*size,0,0});
    };
    // At speed each single-support interval is < half a stride: there
    // really is a brief flight, rather than a sped-up walking pose.
    float stance=jogHold(touch),sw=sat((phase-stance)/(1-stance));
    V a=strike(touch),b=strike(touch+jogStride),foot=mix(a,b,ease(sw));
    foot.y+=std::min(.15f*size,.29f*len(b-a))*std::sin(pi*sw);return foot;
}
inline town::Rig claudia(const Scene& s,Clock c,const Frame& f){
    const float t=c.t,seat=c.jog?beat(t,stop+.34f,board-.06f):1.f;
    const float move=c.jog?beat(t,stop+.10f,board-.23f):1.f;
    // Inside boot boards first, outside boot pushes off the snow. The pelvis
    // shifts onto the rear cushion only AFTER the inside sole has purchase.
    V root=mix(V{.61f,0,-.045f},V{0,0,-.265f},move);
    town::Rig r(town::Claudia,f.point(root),f.yaw,f.scale);
    V feet[2];
    for(int k=0;k<2;k++){
        V onDeck=f.point({k?-.125f:.127f,.087f,k?.126f:.167f});
        if(!c.jog||t>=board)feet[k]=r.local(onDeck);
        else if(t<stop)feet[k]=r.local(jogSole(s,t,k,f.scale));
        else{
            float q=k?beat(t,stop+.05f,stop+.92f):beat(t,stop+.90f,board-.02f);
            V from=jogSole(s,stop,k,f.scale),p=mix(from,onDeck,q);
            p.y+=f.scale*(k?.212f:.173f)*std::sin(pi*q);feet[k]=r.local(p);
        }
    }
    float rhythm=std::sin(2*pi*t/jogStride),joggingNow=(c.jog?1.f:0.f)*(1-beat(t,2.1f,stop));
    float glance=.21f+.32f*(.5f+.5f*std::cos(.78f*t+.31f*(s.seed%7)));
    auto& j=town::joints[town::Claudia];
    constexpr float seatedHip=.256f;
    float deep=j[3].y-j[17].y+.087f-seatedHip;
    r.begin(feet[0],feet[1],mix(.047f,deep,seat),mix(.15f,.12f+.043f*std::sin(t*2.7f),seat),
            .17f*seat+.052f*rhythm*joggingNow,glance,.037f+.036f*std::sin(t*.72f),.42f*rhythm*joggingNow);
    for(int k=0;k<2;k++){
        float side=k?-1.f:1.f;
        V riding={side*.163f,.56f+.022f*std::sin(2.4f*t+k),.33f};
        V walking=r.walkHand(k,town::walkBeat(t,jogStride,joggingNow));
        // The inside mitten keeps the cord when jogging, the free arm swings.
        if(k)walking=r.shoulder(k)+V{-.081f,-.35f,.208f};
        r.palm(k,mix(walking,riding,seat));
    }
    return r;
}
inline town::Path marshalPath(const Scene& s,float t){
    float local=rearClock(s,t);
    float walk=beat(local,.25f,3.65f)*(1-beat(local,7.15f,10.64f));
    auto p=s.cam.ground(699+57*walk,412+6.6f*walk);
    return {p,town::yawTo(s.cam.ground(858,442)-p)};
}
inline town::Rig marshal(const Scene& s,float t){
    float local=rearClock(s,t);
    auto path=[&](float a){return marshalPath(s,a);};
    auto spot=path(t);town::Rig r(5,spot.p,spot.yaw,.66f);
    float speed=sat(len(path(t+.04f).p-path(t-.04f).p)/.072f);
    float arm=town::walkBeat(t,marshalStride,speed);
    r.begin(r.local(town::step(path,t,0,marshalStride,.091f)),
            r.local(town::step(path,t,1,marshalStride,.091f)),.042f,.047f,.047f*arm,
            -.15f+.49f*beat(local,6.2f,9.4f)*(1-beat(local,10,14)),.022f*std::sin(.81f*t),.30f*arm);
    float give=beat(local,4.35f,5.25f)*(1-beat(local,7.40f,8.45f));
    r.palm(0,mix(r.walkHand(0,arm),r.shoulder(0)+V{.29f,.19f+.047f*std::sin(4.5f*t),.175f},give));
    r.palm(1,r.walkHand(1,arm));return r;
}
inline void cord(std::vector<Draw>& out,V hand,V bow,float size){
    V sag=mix(hand,bow,.49f)+V{0,-.063f*size,0};
    vp::line(out,va::Cord,hand,sag);vp::line(out,va::Cord,sag,bow);
}
inline void perform(const Scene& s,std::vector<Draw>& out){
    if(!active(s)||s.time<0)return;
    float t=float(s.time),back=rearClock(s,s.time);
    Frame b=rear(s,back);
    vp::solid(out,va::Toboggan,b.at,b.yaw-pi*.5f,b.scale);
    auto friendRider=vp::seated(va::PineBuyer,b.point({0,0,-.255f}),b.yaw,.15f,.087f,
                                .10f+.027f*std::sin(t*1.7f),-.26f-.23f*beat(back,4.4f,5.8f),t,-.08f);
    friendRider.scale=b.scale;
    float reply=beat(back,4.9f,5.65f)*(1-beat(back,6.5f,7.12f));
    for(int k=0;k<2;k++){
        float side=k?-1.f:1.f;
        vp::arm(friendRider,k,mix(V{side*.162f,.58f,.33f},V{-.28f,1.02f,.21f},k?reply:0));
    }
    cord(out,vp::grip(friendRider,0),b.point({.237f,.392f,.66f}),b.scale);
    friendRider.shadow=false;out.push_back(friendRider);
    marshal(s,t).emit(out);
    Clock c=frontClock(s,s.time);Frame f=front(s,c);
    vp::solid(out,va::Toboggan,f.at,f.yaw-pi*.5f,f.scale);
    auto r=claudia(s,c,f);
    for(int k=0;k<2;k++){
        V tip=r.tip[k];
        if(!k&&c.jog)tip=mix(f.point({.20f,.172f,-.11f}),tip,beat(c.t,stop+.40f,board-.05f));
        cord(out,tip,f.point({k?-.237f:.237f,.392f,.66f}),f.scale);
    }
    r.emit(out); // The caller subsequently adds the visit's matching black garment.
}
}
