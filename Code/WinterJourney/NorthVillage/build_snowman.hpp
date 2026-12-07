#pragma once
#include "village31.hpp"

namespace winter::snowyard {
constexpr float size=.74f;
constexpr V pins[]={{0,.39f,0},{0,.89f,0},{0,1.32f,0},{0,1.535f,0},
                    {.25f,.98f,.02f},{-.25f,.98f,.02f}};
inline float cue(float t,float a,float b){return ease((t-a)/(b-a));}
struct Piece {V at;Rot r;float growth=1;};
inline Piece piece(int k,float t){
    if(k==0){
        float u=cue(t,.7f,8.4f),g=mix(.56f,1.f,u);
        return {{mix(-1.54f,0,u),size*pins[0].y*g,0},rz((1-u)*5.7f),g};
    }
    if(k==1){
        float u=cue(t,4.4f,12.7f),up=cue(t,13.3f,17.2f),set=cue(t,16.75f,17.65f);
        float g=mix(.68f,1.f,u);V floor{mix(1.95f,.48f,u),size*.34f*g,-.15f*(1-u)};
        return {mix(floor,pins[1]*size+V{0,.064f,0},up)-V{0,.064f*set,0},rz((1-u)*5.5f),g};
    }
    if(k==2||k==3){
        bool hat=k==3;float lift=hat?cue(t,28,30.3f):cue(t,18.3f,21.8f);
        float across=hat?cue(t,30.4f,33.4f):cue(t,21.9f,25.9f);
        float seat=hat?cue(t,33.4f,34.4f):cue(t,25.9f,26.8f);
        V floor=hat?V{.83f,.012f,.28f}:V{-1.03f,.25f*size,.24f};
        V p=mix(floor,pins[k]*size,across);p.y=mix(floor.y,pins[k].y*size+.065f,lift)-.065f*seat;
        return {p,ry((1-across)*(hat?-.53f:.60f))};
    }
    float side=k==4?1.f:-1.f;
    float lift=cue(t,36.1f,38),seat=cue(t,38.1f,40.5f);
    auto place=mix(V{side*.78f,.026f,.23f},pins[k]*size+V{side*.14f,0,0},lift);
    return {mix(place,pins[k]*size,seat),rx(1.51f*(1-lift))};
}
struct Task {int k;float grip;};
inline Task job(int who,float t){
    if(who==0){
        if(t<10)return {0,cue(t,0,.7f)*(1-cue(t,8.4f,9.7f))};
        if(t<27.8f)return {2,cue(t,15.4f,18.2f)*(1-cue(t,26.8f,27.7f))};
    }else{
        if(t<21)return {1,cue(t,1.2f,4.3f)*(1-cue(t,17.65f,19.1f))};
        if(t<35)return {3,cue(t,25.5f,28.f)*(1-cue(t,34.4f,34.95f))};
    }
    return {who==0?5:4,cue(t,35.f,36.1f)*(1-cue(t,40.5f,42.1f))};
}
inline float radius(int k){constexpr float r[]={.43f,.34f,.23f,.23f,.03f,.03f};return r[k]*size;}
inline V stance(int who,int k,float t){
    float side=who==0?-1.f:1.f;auto p=piece(k,t);
    // Work from outside the stack, including at the top and the twig sockets.
    float x=p.at.x+side*(.205f+radius(k)*p.growth);
    if(k>0)x=side*std::max(.405f,side*x);
    return {x,0,p.at.z+.035f};
}
inline town::Path path(int who,float t,V origin){
    float s=who==0?-1.f:1.f;V pos;
    if(who==0){
        pos=mix(stance(0,0,t),stance(0,2,t),cue(t,9.7f,15.4f));
        pos=mix(pos,stance(0,5,t),cue(t,27.7f,34.8f));
    }else{
        pos=mix(stance(1,1,t),stance(1,3,t),cue(t,19.2f,25.4f));
        pos=mix(pos,stance(1,4,t),cue(t,34.95f,36.1f));
    }
    pos=pos+V{s*.25f,0,.18f}*cue(t,41.4f,44.1f);
    return {origin+pos,-s*pi*.5f+.24f*cue(t,41.6f,44.6f)*s};
}
inline V palms(int who,int hand,Piece p,int k){
    float side=who==0?-1.f:1.f;
    if(k>=4){float along=hand?.20f:.08f;return p.at+p.r(V{side*along,.39f*along,0}*size);}
    return p.at+V{side*radius(k)*p.growth*(k<4?.70f:0.f),k<2?.04f:0.f,
                  (hand?-side:side)*(k<4?radius(k)*.60f*p.growth:.047f)};
}
inline town::Rig builder(int who,float t,V origin){
    auto route=[&](float at){return path(who,at,origin);};
    auto m=route(t);auto task=job(who,t);auto item=piece(task.k,t);
    town::Rig r(who?1u:0u,m.p,m.yaw);
    float effort=task.grip;float dip=std::clamp(.67f-item.at.y,0.f,.595f)*effort;
    r.begin(r.local(town::step(route,t,0,.89f,.090f)),r.local(town::step(route,t,1,.89f,.090f)),
            .04f+dip,.055f+.75f*dip,.04f,0,.10f+.37f*dip,0,true);
    float speed=sat(len(route(t+.04f).p-route(t-.04f).p)/.06f);
    float wave=cue(t,42,43.2f)*(1-cue(t,45.4f,46.6f));
    for(int h=0;h<2;h++){
        V neutral=r.walkHand(h,town::walkBeat(t,.89f,speed));
        if(h==who)neutral=mix(neutral,r.shoulder(h)+V{h?-.13f:.13f,.12f+.022f*std::sin(5*t),.12f},wave);
        r.palm(h,mix(neutral,r.local(origin+palms(who,h,item,task.k)),effort));
    }
    return r;
}
inline void perform(const Scene& s,std::vector<Draw>& out){
    if(s.story!=Story::Village||s.plate!=31)return;
    float t=float(s.time);V origin=s.cam.ground(916,562);Draw snow;snow.model=30;snow.scale=size;snow.pose.world=origin;
    for(int k=0;k<6;k++){auto part=piece(k,t);Rot r=part.r;
        r.x=r.x*part.growth;r.y=r.y*part.growth;r.z=r.z*part.growth;
        snow.pose.bones[k]=attach(pins[k],part.at*(1/size),r);}
    out.push_back(snow);
    for(int who=0;who<2;who++){auto r=builder(who,t,origin);r.emit(out);}
}
}
