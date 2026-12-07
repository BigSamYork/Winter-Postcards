#pragma once
#include "../RibbonRink/skating.hpp"

namespace workshop {
using namespace rink;
constexpr float height=2.477f,radius=1.04f,rung=.222f,length=2.686454f,cycle=188.f;
#ifdef WINTER_JOURNEY
constexpr bool stagedWorkshop=true;
#else
constexpr bool stagedWorkshop=false;
#endif
constexpr V tree{2.11672f,0,-8.23171f};
constexpr V hooks[]{
#include "Build/anchors.inc"
};
constexpr float schedule[]={1,7,13,19,33,42,51,1.46f,7.46f,13.46f,19.46f,98,107,116,139};
inline int worker(int i){return i<7?0:1;}
inline float fade(float t,float a,float b){return ease((t-a)/(b-a));}
inline V facing(float yaw){return {std::sin(yaw),0,std::cos(yaw)};}
inline float bearing(V d){return std::atan2(d.x,d.z);}
inline float blendAngle(float a,float b,float f){return a+std::remainder(b-a,2*pi)*f;}
struct Ladder {
    Frame pose;V radial,across;
    V at(float h,float side=0,float outward=0)const{return pose({side,h,outward});}
};
inline Ladder ladder(float t){
    float travel=fade(t,74,85),strike=fade(t,164,168);
    float lift=fade(t,70,74)*(1-fade(t,85,89))+strike;
    float angle=mix(stagedWorkshop?-1.48f:-1.165f,.84f,travel);V r=facing(angle),w{r.z,0,-r.x};
    float lean=mix(std::atan2(radius,height),.066f,lift);
    V up=r*(-std::sin(lean))+V{0,std::cos(lean),0};
    return {{{w,up,cross(w,up)},r*radius+V{2.75f*fade(t,168,179),.113f*lift,.045f*fade(t,168,179)}},r,w};
}
inline float climbing(float t,int who){
    if(who==0)return 2*fade(t,28,32.7f)+2*fade(t,38.4f,41.7f)+fade(t,47.2f,50.4f)-5*fade(t,56.5f,65.3f);
#ifdef WINTER_JOURNEY
    return 2*fade(t,92,97.6f)+2*fade(t,103.2f,106.7f)+fade(t,112.2f,115.6f)-5*fade(t,121,132);
#else
    return 2*fade(t,92,97.6f)+2*fade(t,103.2f,106.7f)+fade(t,112.2f,115.6f)-3*fade(t,121,125.3f)
          +6*fade(t,130.7f,138.6f)-8*fade(t,144.5f,157.2f);
#endif
}
#ifdef WINTER_JOURNEY
constexpr float dismount=132.8f;constexpr int elfJobs=14;
#else
constexpr float dismount=158.f;constexpr int elfJobs=15;
#endif
inline bool onLadder(float t,int who){return who==0?(t>=27&&t<=66):(t>=91&&t<=dismount);}
struct Mark {V p;float angle;};
inline Mark blendMark(Mark a,Mark b,float f){return {mix(a.p,b.p,f),blendAngle(a.angle,b.angle,f)};}
inline Mark layout(float t,int who){
    Ladder l=ladder(t);int s=who?1:-1;float section=who?-1.f:1.f;
    auto low=[&](int i){
        V offset{s*.246f,0,.16f};
        if(stagedWorkshop&&!who&&!i)offset={-.13f,0,.33f};
        V p=hooks[who*7+i]+offset;p.y=0;return Mark{p,bearing(offset*(-1))};
    };
    Mark m=low(0);for(int i=1;i<=3;i++)m=blendMark(m,low(i),fade(t,schedule[who*7+i]-1.8f,schedule[who*7+i]-.15f));
    V r=l.radial,w=l.across,b=r*radius;
    Mark climb{b+r*(stagedWorkshop?.265f:.13f),bearing(r*(-1))};
    V rail=l.at(.77f);rail.y=0;
    Mark team{rail+w*(section*(stagedWorkshop?.438f:.294f))+r*(stagedWorkshop?.15f:.118f),bearing(w*(-section*.78f)-r*.61f)};
    Mark brace{rail+w*(section*(stagedWorkshop?.438f:.293f))+r*(stagedWorkshop?.15f:.13f),bearing(w*(-section*.78f)-r*.62f)};
#ifndef WINTER_JOURNEY
    if(!who){
        float pass=fade(t,122,125)*(1-fade(t,130.7f,133.7f));
        brace.p=brace.p+(r*.212f+w*.061f)*pass;
        brace.angle=blendAngle(brace.angle,bearing(w*(-.62f)-r*.82f),pass);
    }
#endif
    // Approach around the front of the lower boughs, not through the trunk.
    Mark aisle{{who?.02f:-.82f,0,1.14f},bearing({-.9f,0,-.2f})};
    m=blendMark(m,aisle,fade(t,23.8f,who?26.8f:25.5f));
    m=blendMark(m,who?brace:climb,fade(t,who?26.8f:25.5f,who?29.9f:27.f));
    m=blendMark(m,team,fade(t,66,69.f));
    m=blendMark(m,who?climb:brace,fade(t,89,91));
#ifdef WINTER_JOURNEY
    Mark aside{rail+w*(section*.46f)+r*.35f,bearing(r*(-1))};
    m=blendMark(m,aside,fade(t,133,137));
#endif
    m=blendMark(m,team,fade(t,158.2f,162.5f));
    if(!stagedWorkshop)return m;
    // At ground level go around the foot of the ladder, not diagonally
    // through the little bay bounded by the two rails.
    float lateral=std::abs(dot(m.p-b,w)),front=dot(m.p-b,r);
    float width=1-fade(lateral,.25f,.435f);
    float pad=t<24.f?0:width*std::max(0.f,.32f-front);
    m.p=m.p+r*pad;
    return m;
}
inline V flatSole(float t,int who,int foot){
    auto m=layout(t,who);return m.p+ry(m.angle)({foot?-.068f:.068f,0,0});
}
inline V groundStep(float t,int who,int foot){
    constexpr float period=.70f,stance=.57f;
    float phase=t/period+foot*.5f+who*.29f;phase-=std::floor(phase);
    float at=t+(.5f*stance-phase)*period;
    V a=flatSole(at,who,foot),b=flatSole(at+period,who,foot);
    float f=sat((phase-stance)/(1-stance));V p=stagedWorkshop?flatSole(at+period*ease(f),who,foot):mix(a,b,ease(f));
    p.y=std::min(.085f,.36f*len(b-a))*std::sin(pi*f);return p;
}
struct Elf {Pose pose;std::array<V,2> hands{},feet{},desired{},pouch{};int active=-1,hand=0;float reachError=0;};
inline V transferGrip(const Ladder& l){return l.at(1.14f,.132f,.174f);}
inline int starHand(int who){return who?1:0;}
inline Elf elf(const Bind& j,float t,int who,V exchangePoint){
    Elf e;auto m=layout(t,who);Ladder l=ladder(t);
    bool high=onLadder(t,who);float level=climbing(t,who);
    V foot[2];float outside=stagedWorkshop?.32f:.115f;
    if(high){
        for(int k=0;k<2;k++){
            float n=std::floor(level),f=sat(2*(level-n)-k);
            float u=n+ease(f);V p=l.at(rung*u,k?.062f:-.062f);
            // The ball of the boot bears on the upper surface of the rung.
            // The moving boot swings towards the climber until its toe clears it.
            p=p+l.radial*(mix(outside,stagedWorkshop?.054f:0.f,ease(u))+(stagedWorkshop?.127f:.043f)*std::sin(pi*f));
            if(stagedWorkshop)p.y+=.015f*ease(u);
            foot[k]=p;
        }
        m.p=(foot[0]+foot[1])*.5f+l.radial*((stagedWorkshop?.074f:.028f)*ease(level));
        m.angle=bearing(l.radial*(-1));m.p.y=0;
    }else for(int k=0;k<2;k++)foot[k]=groundStep(t,who,k);
    auto local=[&](V p){return ry(-m.angle)(p-m.p);};
    auto global=[&](V p){return m.p+ry(m.angle)(p);};
    float breath=.007f*std::sin(t*1.82f+who);
    int working=-1;
    for(int i=0;i<elfJobs;i++)if(worker(i)==who&&t>=schedule[i]&&t<schedule[i]+4.45f)working=i;
    float crouch=0,reach=0;V target{};float dt=0;
    if(working>=0){
        dt=t-schedule[working];target=hooks[working];
        reach=fade(dt,.63f,2.47f)*(1-fade(dt,3.18f,4.42f));
        crouch=std::max(0.f,.93f-target.y)*.61f*reach;
    }
    float carry=fade(t,67.5f,69.7f)*(1-fade(t,89.3f,90.9f))+fade(t,161.2f,163.7f);
    float brace=(who?fade(t,28,30)*(1-fade(t,66,69)):fade(t,88.9f,91.6f)*(1-fade(t,dismount,dismount+3)));
    float fs=(foot[0].y+foot[1].y)*.5f;
    float lean=.045f+.18f*reach+.13f*ease(level)+.10f*carry+.27f*crouch;
    if(stagedWorkshop)lean+=(high?.31f*reach:0)+.16f*carry;
    V hip=(j[3]+j[9])*.5f;
    float shift=stagedWorkshop?.045f*carry:0;
    V pelvis={0,hip.y-j[17].y+fs-.041f-crouch-shift+breath,(high?.007f:-.016f)+shift};
    for(int k=0;k<2;k++){int f=3+k*6;V ankle=local(foot[k])-(j[17+k]-j[f+2]);
        V d=j[f]-hip;float span=(len(j[f+1]-j[f])+len(j[f+2]-j[f+1]))*.997f;
        float x=d.x-ankle.x,z=d.z+pelvis.z-ankle.z;
        pelvis.y=std::min(pelvis.y,ankle.y-d.y+std::sqrt(std::max(.00001f,span*span-x*x-z*z)));}
    auto& bones=e.pose.bones;
    bones[0]=attach(hip,pelvis,rx(lean*.27f));
    bones[1]=attach(j[1],bones[0](j[1]),rx(lean));
    V neck=j[2]+V{0,-.037f,0};float look=.06f,turn=.08f*std::sin(t*.49f+who);
    if(high||brace>.1f)look=-.28f*std::max(ease(level),brace);
    if(working>=0){V eye=bones[1](neck)+V{0,.046f,0},d=local(target)-eye;
        look=mix(look,mix(.32f,std::clamp(-std::atan2(d.y,std::hypot(d.x,d.z)),-.67f,.58f),reach),fade(dt,0,.42f)*(1-fade(dt,3.53f,4.45f)));
        turn+=reach*std::clamp(bearing(d),-.62f,.62f);}
    else look-=.53f*fade(t,156.8f,158.7f)*(1-fade(t,161.6f,164));
    bones[2]=attach(neck,bones[1](neck),ry(turn)*rx(look));
    auto solve=[&](int id,V root,V end,V pole,bool arm,int k){
        V a=j[id],b=j[id+1],c=j[id+2];
        V palm=arm?unit(c-b)*.047f:V{};V distal=c+palm;
        float la=len(b-a),lb=len(distal-b);V u=unit(end-root);
        float dist=std::clamp(len(end-root),std::abs(la-lb)+.0001f,la+lb-.00005f);
        V perp=unit(pole-u*dot(pole,u));float along=(la*la-lb*lb+dist*dist)/(2*dist);
        V mid=root+u*along+perp*std::sqrt(std::max(0.f,la*la-along*along)),tip=root+u*dist;
        Rot lower=aim(distal-b,tip-mid);
        bones[id]=attach(a,root,aim(b-a,mid-root));bones[id+1]=attach(b,mid,lower);
        bones[id+2]=attach(c,bones[id+1](c),arm?lower:Rot{});
        if(arm){e.hands[k]=global(bones[id+2](distal));e.desired[k]=global(end);}
        else e.feet[k]=global(bones[id+2](j[17+k]));
    };
    e.pose.world=tree+m.p;e.pose.yaw=m.angle;
    for(int k=0;k<2;k++){
        int id=3+k*6;float s=k?-1.f:1.f;
        solve(id,bones[0](j[id]),local(foot[k])-(j[17+k]-j[id+2]),{.06f*s,0,1},false,k);
    }
    // Choose the hand on the target side in the worker's own coordinates.
    int hand=working==14?starHand(1):working<0?0:int(local(target).x<0);
    for(int k=0;k<2;k++){
        int id=6+k*6;float s=k?-1.f:1.f;
        V shoulder=bones[1](j[id]);
        V end=shoulder+V{.059f*s,-.273f+.015f*std::cos(t*1.12f+k),.093f};
        V pouch=bones[0](hip+V{s*.109f,.041f,.102f});
        e.pouch[k]=global(pouch);
        if(high){
            float n=std::floor(level),f=ease(2*(level-n)-(1-k));
            float hh=rung*(n+f+(k?4:3));
            float load=who?fade(t,91,92)*(1-fade(t,dismount-.8f,dismount)):fade(t,27,28)*(1-fade(t,65.3f,66));
            end=mix(end,local(l.at(std::min(hh,length-.07f),k?.116f:-.116f,.018f+.033f*std::sin(f*pi))),load);
        }
        if(brace>0||carry>0){
            float side=who?-1.f:1.f;
            V grip=l.at(k?.67f:.89f,side*.15f,.010f);
            end=mix(end,local(grip),std::max(carry,brace));
        }
        if(elfJobs==15&&k==starHand(who)&&t>=125&&t<143.45f){
            V exchange=local(exchangePoint+(who?V{0,.050f,0}:V{}));
            if(!who){
                end=mix(end,pouch,fade(t,125,125.65f));
                end=mix(end,exchange,fade(t,125.7f,127.8f));
                end=mix(end,local(l.at(k?.67f:.89f,.15f,.010f)),fade(t,128.6f,130.7f));
            }else{
                end=mix(end,exchange,fade(t,125.6f,127.8f)*(1-fade(t,128.6f,130.5f)));
                end=mix(end,shoulder+V{s*.063f,-.18f,.16f},fade(t,128.6f,130.5f)*(1-fade(t,142.6f,143.45f)));
            }
        }
        if(working>=0&&k==hand){
            V rest=working==14?end:mix(end,pouch,fade(dt,0,.40f)*(1-fade(dt,3.6f,4.43f)));
            end=mix(rest,local(target),reach);end.y+=.047f*std::sin(pi*reach);
        }
        solve(id,shoulder,end,{s*.66f,-.83f,-.34f},true,k);
    }
    if(working>=0){e.active=working;e.hand=hand;e.reachError=len(e.hands[hand]-target);}
    for(int k=15;k<17;k++){auto& parent=bones[k==15?1:15];bones[k]=attach(j[k],parent(j[k]),parent.r*rx(.10f+.07f*std::sin(2.4f*t+k)));}
    return e;
}
inline std::array<Pose,3> poses(const std::array<Bind,2>& cast,float t,std::array<Elf,2>& workers){
    std::array<Pose,3> result{};
    V exchange=transferGrip(ladder(t));
    for(int i=0;i<2;i++)workers[i]=elf(cast[i],t,i,exchange);
    if(elfJobs==15&&t>=125&&t<130.7f){
        // Solve the common socket inside BOTH arm-reach volumes; the two
        // mittens hold different points on the same five-centimetre sleeve.
        V center[2];float span[2];
        for(int i=0;i<2;i++){
            auto& p=workers[i].pose;auto& j=cast[i];int arm=6+6*starHand(i);
            center[i]=p.world-tree+ry(p.yaw)(p.bones[1](j[arm]))-V{0,i*.050f,0};
            span[i]=len(j[arm+1]-j[arm])+len(j[arm+2]-j[arm+1])+.043f;
        }
        for(int n=0;n<8;n++)for(int i=0;i<2;i++){
            auto d=exchange-center[i];if(len(d)>span[i])exchange=center[i]+unit(d)*span[i];
        }
        for(int i=0;i<2;i++)workers[i]=elf(cast[i],t,i,exchange);
    }
    for(int i=0;i<2;i++)result[i]=workers[i].pose;
    auto& props=result[2];props.world=tree;props.bones[1]=ladder(t).pose;
    for(int i=0;i<15;i++){
        auto& e=workers[worker(i)];float dt=t-schedule[i];V p=hooks[i];
        if(dt<.38f)p.y=-30;
        else if(dt<2.73f)p=e.hands[e.hand];
        float age=std::max(0.f,dt-2.73f);
        Rot swing=rz(.14f*std::exp(-age*1.53f)*std::sin(age*9)*((i&1)?-1.f:1.f));
        if(i==14){
            if(t<125.65f)p=workers[0].pouch[starHand(0)];
            else if(t<128.28f)p=workers[0].hands[starHand(0)];
            else if(dt<2.73f)p=workers[1].hands[starHand(1)]-V{0,.05f*(1-fade(dt,0,.63f)),0};
            swing=rz(pi*(1-fade(t,125.7f,127.55f)));
        }else if(dt<.71f){
            float f=fade(dt,.38f,.71f);swing.x=swing.x*f;swing.y=swing.y*f;swing.z=swing.z*f;
        }
        props.bones[2+i]={swing,p};
    }
    return result;
}
}
