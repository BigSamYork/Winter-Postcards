#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace rink {
constexpr float pi=3.14159265359f;
struct V {float x=0,y=0,z=0;};
inline V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline V operator*(V a,float f){return {a.x*f,a.y*f,a.z*f};}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline float len(V a){return std::sqrt(dot(a,a));}
inline V unit(V a){return a*(1/std::max(1.e-7f,len(a)));}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float sat(float x){return std::clamp(x,0.f,1.f);}
inline float ease(float x){x=sat(x);return x*x*(3-2*x);}
inline float mix(float a,float b,float f){return a+(b-a)*f;}
inline V mix(V a,V b,float f){return a+(b-a)*f;}
struct Rot {V x{1,0,0},y{0,1,0},z{0,0,1};V operator()(V a)const{return x*a.x+y*a.y+z*a.z;}};
inline Rot operator*(Rot a,Rot b){return {a(b.x),a(b.y),a(b.z)};}
inline Rot rx(float a){float c=std::cos(a),s=std::sin(a);return {{1,0,0},{0,c,s},{0,-s,c}};}
inline Rot ry(float a){float c=std::cos(a),s=std::sin(a);return {{c,0,-s},{0,1,0},{s,0,c}};}
inline Rot rz(float a){float c=std::cos(a),s=std::sin(a);return {{c,s,0},{-s,c,0},{0,0,1}};}
inline Rot aim(V a,V b){
    a=unit(a);b=unit(b);V axis=cross(a,b);float c=std::clamp(dot(a,b),-1.f,1.f);
    if(c<-.99995f){auto n=unit(cross(a,std::abs(a.x)<.8f?V{1,0,0}:V{0,1,0}));auto turn=[&](V p){return n*(2*dot(n,p))-p;};return {turn({1,0,0}),turn({0,1,0}),turn({0,0,1})};}
    auto turn=[&](V p){return p+cross(axis,p)+cross(axis,cross(axis,p))*(1/(1+c));};
    return {turn({1,0,0}),turn({0,1,0}),turn({0,0,1})};
}
struct Frame {Rot r;V offset;V operator()(V p)const{return r(p)+offset;}};
inline Frame attach(V from,V to,Rot r){return {r,to-r(from)};}
using Bind=std::array<V,19>;
struct Pose {
    std::array<Frame,17> bones;
    V world;float yaw=0,air=0,spin=0,spiral=0;std::array<V,2> soles{};
};
inline float rampIntegral(float t,float duration){if(t<=0)return 0;if(t>=duration)return t-duration*.5f;float u=t/duration;return duration*u*u*u*(1-.5f*u);}
struct SkateTrack {V world;double elapsed;float yaw,a,speed,spinU,spin,spiral,air,compress;};
inline SkateTrack skateTrack(int who,double time,uint32_t seed){
    // Three phase-separated lanes share the same clock. A spin removes
    // travel distance with an integrated ramp, rather than rotating a gliding foot.
    constexpr float period=27,brake=1.25f,wait=3.25f;
    double elapsed=time+who*9.+(seed%193)*.033;
    auto lap=static_cast<int64_t>(std::floor(elapsed/period));float t=float(elapsed-period*lap);
    uint32_t timing=uint32_t(lap)*0x9e3779b9u+uint32_t(who)*0xa51ed21bu+seed+127;
    timing^=timing>>16;timing*=0x7feb352du;timing^=timing>>15;
    bool doSpin=(timing%7)<4;
    float stop=12.2f,dt=t-stop;
    float coast=rampIntegral(dt,brake)-rampIntegral(dt-wait,brake);
    float path=doSpin?(t-coast)/(period-wait):t/period,ang=2*pi*path+.36f;
    float speed=doSpin?1-ease(dt/brake)+ease((dt-wait)/brake):1.f;
    float spin=doSpin?ease(dt/brake)*(1-ease((dt-wait)/brake)):0.f;
    float focus=(t-3.1f),spiral=ease(focus/1.45f)*(1-ease((focus-4.8f)/1.40f));
    int routine=int((timing>>8)%3);
    if(routine!=1||who!=0)spiral=0;
    float jumpTime=t-6.15f,flight=.44f,air=0,turn=0,compress=0;
    if(routine==2){
        float u=sat(jumpTime/flight);air=4*.232f*u*(1-u);
        turn=2*pi*ease(u);
        compress=ease((jumpTime+.70f)/.46f)*(1-ease((jumpTime+.24f)/.24f))+
                 ease((jumpTime-flight)/.12f)*(1-ease((jumpTime-flight-.12f)/.45f));
    }
    float radX=4.34f+.17f*who,radZ=1.89f+.12f*who;
    float a=ang+who*.032f;
    float arcStyle=std::sin(pi*path);radZ+=.22f*arcStyle*arcStyle*((timing>>24)/127.5f-1.f);
    V world={radX*std::cos(a),air,-(9.23f+radZ*std::sin(a)+who*.10f)};
    float tangent=std::atan2(-radX*std::sin(a),-radZ*std::cos(a));
    float spinU=doSpin?sat((dt-.89f)/2.77f):0;float yaw=tangent+turn+((timing&32)?-1:1)*2*pi*(1+int((timing>>5)%3))*ease(spinU);
    return {world,elapsed,yaw,a,speed,spinU,spin,spiral,air,compress};
}
#if defined(WINTER_JOURNEY) || defined(RINK_FESTIVE)
inline Rot twistAbout(V axis,float angle){
    axis=unit(axis);float c=std::cos(angle),s=std::sin(angle);
    auto turn=[&](V v){return v*c+cross(axis,v)*s+axis*(dot(axis,v)*(1-c));};
    return {turn({1,0,0}),turn({0,1,0}),turn({0,0,1})};
}
struct ClothSample {V pos;float yaw;};
template<class Sample>
inline void drapeScarf(const Bind& j,Pose& p,int who,double time,V air,Sample sample){
    // Finite, causal history. A seek, skipped frame, reflection or paused
    // repaint starts with exactly the same velocity and landing impulse.
    constexpr float dt=.08f;
    std::array<V,10> velocity{};std::array<float,10> angular{};
    auto now=sample(time);Rot local=ry(-now.yaw);
    for(int i=0;i<10;i++){
        auto past=sample(time-(i+1)*double(dt));float d=now.yaw-past.yaw;
        velocity[i]=local((now.pos-past.pos)*(1/dt));
        angular[i]=std::atan2(std::sin(d),std::cos(d))/dt;
        now=past;
    }
    air=local(air);
    float sign=who==0?-1.f:1.f;
    V upper=j[16]-j[15];
    // End of the knitted spine in make_festive.py (not its projecting fringe).
    float scale=-upper.y/(.18f*.48f+.112f*.48f*.48f);
    V lower=V{sign*.116f,-.292f,-(.48f+.025f*who)}*scale-upper;
    for(int k=0;k<2;k++){
        V force{};float omega=0,load=0,total=0,weight=1;
        for(int i=0;i<9;i++){
            float w=angular[i],radius=k?.29f:.14f;
            V relative=air-velocity[i],accel=(velocity[i]-velocity[i+1])*(1/dt);
            // Air drag on the moving hem, centripetal reaction away from
            // the turning path and outward extension around a pivoting body.
            V drag=relative*(len(relative)*(k?6.8f:5.1f));
            float orbit=std::min(28.f,radius*w*w);
            V f={drag.x-2.6f*accel.x+std::copysign(.67f*orbit,w),
                 -9.81f+drag.y-.85f*accel.y,
                 drag.z-accel.z-.70f*orbit};
            f.y=std::clamp(f.y,-30.f,2.f);
            force=force+f*weight;omega+=weight*w;
            load+=weight*sat((len(relative)*len(relative)+orbit)*.55f);
            total+=weight;weight*=k?.76f:.43f;
        }
        force=force*(1/total);omega/=total;load/=total;
        V rest=k?lower:upper,from=p.bones[k?15:1](j[k+15]);
        // Backstops measured on the existing knit/denim, not a cone behind
        // the head. The shoulder follows the chest; the belt follows the hips.
        constexpr float back[2][3]={{-.116f,-.166f,-.152f},{-.157f,-.176f,-.155f}};
        float distance=len(upper)+(k?len(lower):0);
        auto guide=p.bones[k?0:1]({j[15].x,j[15].y-distance*.91f,back[k][who]});
        V dir=unit(force);float z=std::clamp((guide.z-from.z)/len(rest),-.86f,0.f);
        if(dir.z>z){
            V xy=unit({dir.x,std::min(-.01f,dir.y),0});
            dir=xy*std::sqrt(1-z*z)+V{0,0,z};
        }
        // Register the broad knitted face to the back at low load. Aligning
        // only the two spine vectors leaves the authored ~90° hem twist intact.
        float u=k?1.f:.39f;
        V tangent=unit({sign*(.116f+.040f*pi*std::cos(pi*u)),-.18f-.224f*u,
                         -(.48f+.025f*who)-.015f*pi*std::cos(pi*u)});
        V width=twistAbout(tangent,sign*(.32f+1.4f*u-.49f*std::sin(2*pi*u+.38f*who)))(unit(cross(tangent,{0,1,0})));
        Rot bend=aim(rest,dir);
        V old=bend(width);old=unit(old-dir*dot(old,dir));
        V level=p.bones[1].r.x;level=unit(level-dir*dot(level,dir));
        double phase=time*4.1+who*1.9-k*1.20;
        float roll=std::atan2(dot(dir,cross(old,level)),dot(old,level))
                  +sign*.075f+load*((k?.25f:.09f)*float(std::sin(phase)))+.36f*std::tanh(omega*.20f);
        p.bones[15+k]=attach(j[15+k],from,twistAbout(dir,roll)*bend);
    }
}
inline void festiveScarf(const Bind& j,Pose& p,int who,double time,uint32_t seed){
    double t=time+1.81*who+(seed%653)*.031;
    V breeze={.055f+.055f*float(std::sin(.91*t)),0,.035f*float(std::sin(.68*t+.4))};
    drapeScarf(j,p,who,time,breeze,[&](double at){
        auto m=skateTrack(who,at,seed);
        // The hips also crouch before takeoff and on contact.
        return ClothSample{m.world+V{0,-.10f*m.compress*(j[2].y-j[17].y)/1.54f,0},m.yaw};
    });
}
#endif
inline Pose skate(const Bind& j,int who,double time,uint32_t seed){
    auto [world,elapsed,yaw,a,speed,spinU,spin,spiral,air,compress]=skateTrack(who,time,seed);
    Pose p;p.world=world;p.yaw=yaw;
    p.air=air;p.spin=spin;p.spiral=spiral;
    float cyc=float(std::fmod(elapsed*(.82+.025*who),1.)),phase=2*pi*cyc;
    float active=speed*(1-spiral)*(1-sat(air/.16f));
    float push=std::sin(phase),roll=active*(.074f*push+.085f+.035f*std::cos(a));
    V hip=(j[3]+j[9])*.5f;
    float hscale=(j[2].y-j[17].y)/1.54f;
    V hipPos={active*.068f*push*hscale,hip.y-j[17].y-(.095f+.025f*std::cos(phase*2)*active+.10f*compress+.055f*spiral)*hscale,
              -.025f*active};
    Rot pel=ry(.10f*push*active)*rz(roll+.045f*spiral)*rx(.08f+.08f*compress);
    std::array<V,2> ankle;std::array<Rot,2> boot;
    for(int k=0;k<2;k++){
        float s=k?-1.f:1.f,u=std::fmod(cyc+k*.5f,1.f),swing=sat((u-.60f)/.40f);
        float arc=std::sin(pi*swing);float load=1-arc;
        float side=mix(.057f,.225f,ease(u/.60f))-.168f*ease(swing);
        float reach=mix(.105f,-.157f,ease(u/.60f))+.262f*ease(swing);
        V contact={s*side,.132f*arc*arc,reach};
        float strideLift=contact.y;
        contact=mix(contact,k?V{-.14f,.26f,-.21f}:V{0,0,0},spin);
        contact=mix(contact,k?V{-.17f,.64f,-.54f}:V{.012f,0,.10f},spiral);
        // Transfer load to the pivot blade before lifting the trailing one.
        // Blending two poses independently can put both feet in mid-air.
        float trick=std::max(spin,spiral);
        contact.y=k?mix(strideLift,spin>spiral?.26f:.64f,ease((trick-.43f)/.57f)):
                    strideLift*(1-ease(trick/.43f));
        contact=mix(contact,V{s*.068f,k?.12f:.057f,-.049f},sat(air/.17f));
        contact=contact*hscale;int f=5+k*6;
        boot[k]=ry(s*(.22f*load+.045f)*active)*rx(-.16f*arc*active+(k?-.64f*spiral-.38f*spin:0))*rz(-s*.018f*load*active);
        ankle[k]=contact-boot[k](j[17+k]-j[f]);
        // Lower the pelvis if necessary, never stretch a straight supporting knee.
        V rel=pel(j[f-2]-hip);float x=hipPos.x+rel.x-ankle[k].x,z=hipPos.z+rel.z-ankle[k].z;
        float longLeg=(len(j[f-1]-j[f-2])+len(j[f]-j[f-1]))*.994f;
        hipPos.y=std::min(hipPos.y,ankle[k].y-rel.y+std::sqrt(std::max(.001f,longLeg*longLeg-x*x-z*z)));
    }
    p.bones[0]=attach(hip,hipPos,pel);
    Rot chest=rz(roll*.52f+.06f*spiral)*ry(-.17f*push*active-.10f*spiral)*rx(.16f+.60f*spiral+.14f*compress);
    p.bones[1]=attach(j[1],p.bones[0](j[1]),chest);
    V neck=j[2]+V{0,-.066f,0};
    Rot head=ry(.18f+.11f*std::sin(float(std::fmod(elapsed,100.)*.70))-.18f*spin)*rx(.02f+.16f*spiral)*rz(-.027f*push);
    p.bones[2]=attach(neck,p.bones[1](neck),head);
    auto chain=[&](int first,V root,V end,V pole,Rot palm){
        auto a=j[first],b=j[first+1],c=j[first+2];float upper=len(b-a),lower=len(c-b);
        V u=unit(end-root);float dist=std::clamp(len(end-root),std::abs(upper-lower)+.0002f,upper+lower-.0001f);
        V v=unit(pole-u*dot(pole,u));float along=(upper*upper-lower*lower+dist*dist)/(2*dist);
        V mid=root+u*along+v*std::sqrt(std::max(0.f,upper*upper-along*along));
        V tip=root+u*dist;
        p.bones[first]=attach(a,root,aim(b-a,mid-root));p.bones[first+1]=attach(b,mid,aim(c-b,tip-mid));
        if(first==6||first==12)
            palm=aim(c-b,unit(tip-mid)+V{0,-.16f,0});
        p.bones[first+2]=attach(c,tip,palm);
    };
    for(int k=0;k<2;k++){
        int f=3+k*6;float s=k?-1.f:1.f;
        chain(f,p.bones[0](j[f]),ankle[k],V{.09f*s,0,1},boot[k]);
        p.soles[k]=p.bones[f+2](j[17+k]);
        V shoulder=p.bones[1](j[f+3]);float arm=len(j[f+4]-j[f+3])+len(j[f+5]-j[f+4]);
        float balance=.13f*std::cos(a+.6f*who);
        V to={s*(.48f+balance+s*.13f*push),-.68f+.10f*s*push,.16f-s*.28f*push};
        to=mix(to,V{s*.92f,.04f+(k?.06f:-.04f),k?.23f:-.16f},spiral);
        float tuck=std::sin(pi*spinU);
        to=mix(to,V{s*(.90f-.99f*tuck),-.12f-.31f*tuck,.12f+.40f*tuck},spin);
        to=mix(to,V{-.12f*s,-.32f,.48f},sat(air/.16f));
        V wrist=shoulder+to*arm;
        chain(f+3,shoulder,wrist,{s*.45f,-1,-.67f},aim(j[f+5]-j[f+4],unit(to+V{0,-.3f,0})));
    }
#if defined(WINTER_JOURNEY) || defined(RINK_FESTIVE)
    // Only the new long scarf has its second pivot this far behind the nape.
    // Other Winter Postcards casts can reuse skate() with their original rig.
    if(j[15].z-j[16].z>.21f)festiveScarf(j,p,who,time,seed);
    else
#endif
    for(int k=15;k<=16;k++){
        float flutter=.12f*std::sin(float(std::fmod(elapsed,1000.))*4.4f+(k-15)*.92f);
        int parent=k==15?1:15;Rot r=p.bones[parent].r*rx(.15f+.19f*speed+flutter)*rz(flutter*.8f);
        p.bones[k]=attach(j[k],p.bones[parent](j[k]),r);
    }
    return p;
}
}
