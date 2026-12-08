// Included by the off-screen wardrobe study, never by a player.
struct Clothes {Mesh tail,back;std::vector<unsigned> triangles;};
std::array<Clothes,3> garments(){
    Blob b(101);b.take(8);auto n=b.u32();for(unsigned i=0;i<n;i++)b.take(b.u32());
    std::array<Clothes,3> result;
    for(auto& g:result){
        b.take(sizeof(Bind));auto parts=b.u32();
        for(unsigned i=0;i<parts;i++){
            auto nv=b.u32(),ni=b.u32();b.take(8);auto kind=b.u32();
            auto v=b.take(nv*sizeof(Vertex));auto indices=b.take(ni*4);
            if(kind==71){g.tail.resize(nv);memcpy(g.tail.data(),v,nv*sizeof(Vertex));}
            if(kind==74||kind==1){
                auto base=g.back.size();g.back.resize(base+nv);memcpy(&g.back[base],v,nv*sizeof(Vertex));
                auto first=g.triangles.size();g.triangles.resize(first+ni);memcpy(&g.triangles[first],indices,4*ni);
                for(auto k=first;k<g.triangles.size();k++)g.triangles[k]+=unsigned(base);
            }
        }
        if(g.tail.size()<=41*21+40||g.triangles.empty())throw std::runtime_error("Missing scarf or outerwear");
    }
    return result;
}
struct ScarfCue {const char* name;int actor;unsigned seed;double t;};
constexpr ScarfCue scarfCues[]{
    {"slow-corner",0,0,10.50},{"rear-corner",0,0,25.65},{"glide",0,0,4.3},{"braking",0,0,13.0},
    {"spin-plus",0,0,14.4},{"spin-minus",1,0,5.45},{"unwinding",1,0,6.71},{"post-spin",1,0,7.28},
    {"takeoff",2,0,15.18},{"apex",2,0,15.37},{"landing",2,0,15.60},{"recovery",2,0,16.29}
};
struct ScarfMeasure {
    float speed,omega,drop,trail,side,width,thick,tilt,nearGap,meanGap;
    int hits;size_t worstVertex=0;
};
V skin(const Vertex& v,const Pose& p){
    V q{};for(int i=0;i<4;i++)q=q+p.bones[v.j[i]](v.p)*v.w[i];return q;
}
ScarfMeasure measureScarf(const Clothes& g,const Bind& j,const Pose& p,int a,double t,unsigned seed,bool dense=false){
    auto w=[&](V q){return p.world+ry(p.yaw)(q);};
    auto edge=[&](int r,int c){return w(cloth(g.tail[r*21+c],p,a));};
    auto hem=(edge(40,0)+edge(40,10))*.5f,nape=w(p.bones[1](j[15]));
    auto delta=ry(-p.yaw)(hem-nape),width=edge(40,0)-edge(40,10);
    auto span=[&](int r,int c,int d){return len(edge(r,c)-edge(r,d));};
    auto prev=skateTrack(a,t-.01,seed),next=skateTrack(a,t+.01,seed);
    auto v=(next.world-prev.world)*50;float dyaw=next.yaw-prev.yaw;
    ScarfMeasure m{std::hypot(v.x,v.z),std::atan2(std::sin(dyaw),std::cos(dyaw))*50,
        -delta.y,-delta.z,delta.x,len(width),1,0,9,0,0};
    // Depth is along the skater's horizontal back normal; transform both
    // skinned garments into the same yaw frame (translation cancels).
    std::vector<V> surface;surface.reserve(g.back.size());
    for(const auto& q:g.back)surface.push_back(skin(q,p));
    std::array<std::vector<size_t>,64> rows;
    auto row=[](float y){return std::clamp(int(y*32),0,63);};
    for(size_t i=0;i<g.triangles.size();i+=3){
        auto a=surface[g.triangles[i]],b=surface[g.triangles[i+1]],c=surface[g.triangles[i+2]];
        for(int k=row(std::min({a.y,b.y,c.y})),last=row(std::max({a.y,b.y,c.y}));k<=last;k++)rows[k].push_back(i);
    }
    auto probe=[&](const Vertex& vertex){
            auto q=cloth(vertex,p,a);
            float rear=100;
            for(auto i:rows[row(q.y)]){
                V a=surface[g.triangles[i]],ab=surface[g.triangles[i+1]]-a,ac=surface[g.triangles[i+2]]-a;
                float det=ab.x*ac.y-ab.y*ac.x;if(std::abs(det)<1.e-9f)continue;
                V d=q-a;float u=(d.x*ac.y-d.y*ac.x)/det, v=(ab.x*d.y-ab.y*d.x)/det;
                if(u>=0&&v>=0&&u+v<=1)rear=std::min(rear,a.z+u*ab.z+v*ac.z);
            }
            if(rear<99){float gap=rear-q.z;
                if(gap<m.nearGap){m.nearGap=gap;m.worstVertex=size_t(&vertex-g.tail.data());}
                m.meanGap+=gap;m.hits++;}
    };
    for(int r=dense?3:4;r<=40;r+=dense?1:2){
        m.thick=std::min(m.thick,span(r,5,15));
        for(int c=0;c<20;c+=dense?1:2)probe(g.tail[21*r+c]);
    }
    // Tassels have their own UV topology, not another ribbon ring.
    for(size_t i=41*21+40;i<g.tail.size();i+=dense?1:17)probe(g.tail[i]);
    if(m.hits)m.meanGap/=m.hits;
    auto tangent=unit((edge(40,0)+edge(40,10))-(edge(36,0)+edge(36,10)));
    auto lateral=unit(ry(p.yaw)({1,0,0})-tangent*dot(ry(p.yaw)({1,0,0}),tangent));
    m.tilt=std::acos(std::clamp(std::abs(dot(unit(width),lateral)),0.f,1.f))*180/pi;
    return m;
}
void measureCues(Renderer& r,std::ostream& out){
    auto g=garments();
    out<<"cue adult seed seconds speed_m/s yaw_rad/s drop_m trail_m side_m hemWidth_m minThickness_m hemRoll_deg minGap_m meanGap_m hits\n";
    for(auto c:scarfCues){
        auto& j=r.actors[c.actor].bind;auto p=skate(j,c.actor,c.t,c.seed);
        auto m=measureScarf(g[c.actor],j,p,c.actor,c.t,c.seed,true);
        out<<c.name<<' '<<c.actor+1<<' '<<c.seed<<' '<<c.t<<' '<<m.speed<<' '<<m.omega<<' '<<m.drop<<' '<<m.trail
           <<' '<<m.side<<' '<<m.width<<' '<<m.thick<<' '<<m.tilt<<' '<<m.nearGap<<' '<<m.meanGap<<' '<<m.hits<<'\n';
    }
}
void checkScarf(Renderer& r,std::ostream& out){
    auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
    auto g=garments();out<<"\nShirt drape and recovery (spin, 0.04s / 0.18s / 0.84s after the turn):\n";
    for(int a=0;a<3;a++){
        auto& j=r.actors[a].bind;auto body=skate(j,a,12.9-a*9,0);body.world={};body.yaw=0;
        auto drive=[&](double t,auto path){
            Pose p=body;drapeScarf(j,p,a,t,path);return p;
        };
        auto still=[](double){return ClothSample{0,0,0};};
        auto curve=[](double t){return ClothSample{float(.7*t),0,0};};
        auto spin=[](double t){return ClothSample{float(10*t),0,.5f};};
        auto stop=[](double t){return ClothSample{float(10*std::min(0.,t)),0,t<0?.5f:1.f};};
        auto hem=[&](const Pose& p){return (cloth(g[a].tail[840],p,a)+cloth(g[a].tail[850],p,a))*.5f;};
        auto rest=drive(0,still),fast=drive(0,spin);
        auto m=measureScarf(g[a],j,rest,a,0,0,true);
        auto after=[&](double t){return len(hem(drive(t,stop))-hem(rest));};
        float offset=len(hem(fast)-hem(rest)),early=after(.04),late=after(.18),settled=after(.84);
        out<<"Adult "<<a+1<<" still: drop "<<m.drop<<" trail "<<m.trail<<" mean/min back gap "<<m.meanGap<<"/"<<m.nearGap
           <<" m; thickness "<<m.thick<<" roll "<<m.tilt<<" degrees; fast/stop hem offsets "<<offset<<' '<<early<<' '<<late<<' '<<settled<<" m\n";
        check(m.drop>.49f&&m.trail<.26f&&m.meanGap<.115f&&m.nearGap>=0&&m.tilt<18&&m.thick>.017f,"Held scarf no longer rests down along the back");
        check(offset>.23f&&early>.045f&&early>late&&settled<.00005f,"Missing release lag or permanent drift after stop");
        check(len(hem(drive(0,curve))-hem(rest))<.00005f,"A normal gliding turn lifted the scarf");

        float minGap=9,thin=9,maxStep=0,pin=0,hinge=0;int samples=0;double worstTime=0;unsigned worstSeed=0;
        for(auto seed:{0u,43u,7171u}){
            V last{};std::vector<V> expected;
            for(int i=0;i<=(seed==0?189:54)*60;i++){
                double t=i/60.;Pose p=skate(j,a,t,seed);auto tip=p.world+ry(p.yaw)(hem(p));
                if(i)maxStep=std::max(maxStep,len(tip-last));last=tip;
                hinge=std::max(hinge,len(p.bones[15](j[16])-p.bones[16](j[16])));
                for(int k=0;k<21;k++)pin=std::max(pin,len(cloth(g[a].tail[k],p,a)-p.bones[1](g[a].tail[k].p)));
                if(i%10==0){
                    auto s=measureScarf(g[a],j,p,a,t,seed);samples++;
                    if(s.hits&&s.nearGap<minGap){minGap=s.nearGap;worstTime=t;worstSeed=seed;}
                    thin=std::min(thin,s.thick);
                    expected.push_back(tip);
                }
            }
            for(int n=int(expected.size())-1;n>=0;n-=11){
                auto seek=skate(j,a,(n*10)/60.,seed);
                check(len(seek.world+ry(seek.yaw)(hem(seek))-expected[n])==0,"Reverse seek pose drift");
            }
        }
        out<<"Adult "<<a+1<<" ("<<samples<<" back ray poses @6 Hz): worst signed gap "<<minGap
           <<" m at "<<worstTime<<" s / seed "<<worstSeed<<", min thickness "<<thin<<" m; @60 Hz max hem step "<<maxStep<<" m, pin/hinge errors "<<pin<<"/"<<hinge<<" m\n";
        check(minGap>=0&&thin>.014f&&maxStep<.32f&&pin<1.e-6f&&hinge<2.e-6f,"Packed cloth sweep failed");
        float denseGap=9;double denseTime=0;size_t ring=0;
        for(int lap=0;lap<7;lap++)for(double local:{1.2,2.4,3.2,3.6,3.9,4.2,4.55,5.4,6.14,6.27,6.37,6.53,6.70,7.90,8.35,8.75,9.2,13.4,14.4,15.2,16.0,22.0}){
            double t=27.*lap-9.*a+local;
            auto s=measureScarf(g[a],j,skate(j,a,t,0),a,t,0,true);
            if(s.hits&&s.nearGap<denseGap){denseGap=s.nearGap;denseTime=t;ring=s.worstVertex;}
        }
        out<<"154 dense transition/extreme poses: minimum jacket clearance "<<denseGap<<" m at "<<denseTime<<" s, knit vertex "<<ring<<'\n';
        check(denseGap>=0,"Extreme-pose dense knit/back intersection");
    }
    auto cue=[&](int i){auto c=scarfCues[i];auto& j=r.actors[c.actor].bind;
        return measureScarf(g[c.actor],j,skate(j,c.actor,c.t,c.seed),c.actor,c.t,c.seed,true);};
    auto slow=cue(1),fast=cue(2),plus=cue(4),minus=cue(5),unwind=cue(6),leave=cue(7),up=cue(8),land=cue(10),reset=cue(11);
    // The full-speed cue is a forward-leaning spiral: clearance to its
    // actual posed shirt matters, not a world-vertical hem-to-neck vector.
    check(slow.drop>.49f&&slow.meanGap<.09f&&fast.meanGap<.09f&&fast.nearGap>=0&&fast.tilt<15,"Scarf flared during ordinary skating");
    check(plus.side>.18f&&minus.side<-.18f&&unwind.side<-.06f&&std::abs(leave.side)<.08f,"Pivot lag or handedness failed");
    check(land.trail>up.trail+.14f&&reset.drop>land.drop+.14f&&land.side>reset.side+.10f,"Jump/landing lag or recovery failed");
}
