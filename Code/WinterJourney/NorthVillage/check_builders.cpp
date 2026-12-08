#include "build_snowman.hpp"
#include "../visits.hpp"
#include <cstdio>
#include <chrono>
#include <fstream>
#include <string>
using namespace winter;
namespace {
#include "builder_mesh_check.inl"
float flat(V p){return std::hypot(p.x,p.z);}
void expect(bool v,const char* why){if(!v)throw std::runtime_error(why);}
void rallyStudy(Scene s,V origin){
    using namespace snowyard;
    int misses=0,catches=0,fresh=0,early=0;float drop=99,dodge=999,shoeGap=999,shooterMotion=0,puffGap=0,groundGap=0,scoops=0,pathError=0;
    auto sample=[&](float t){std::vector<Draw> v;s.time=t;perform(s,v);return v;};
    auto head=[](const town::Rig& r){return r.world(r.pose.bones[2](town::joints[r.id][2]));};
    for(unsigned seed=0;seed<32;seed++)for(int i=0;i<3;i++){
        s.seed=seed;float base=gameStart+i*game::exchange;
        game::Rally a(game::yardPitch(origin,seed),i);auto g=a.b;int recv=1-g.who;
        auto f=game::flight(a);float air=f.duration,start=base+g.release,end=start+air;
        auto empty=sample(start-1.30f),build=sample(start-1.19f),full=sample(start-1.0f);
        if(!a.carried){
            expect(empty.size()==3&&build.size()==4&&build.back().model==9&&build.back().scale<.40f&&full.size()==4&&full.back().scale>.81f,"fresh snow did not form in empty hand");
            auto tip=builder(g.who,start-1.19f,origin,seed).tip[g.hand];scoops=std::max(scoops,tip.y);
            expect(tip.y<.092f&&len(build.back().pose.world-tip)<.0002f,"fresh scoop missed the ground/mitten");++fresh;
        }else expect(empty.size()==4&&empty.back().model==9&&empty.back().scale>.81f,"caught snowball not carried into reply");
        auto launch=builder(g.who,start,origin,seed).tip[g.hand];
        auto last=sample(end-.0005f),after=sample(end+.0005f);expect(last.size()==4&&last.back().model==9&&after.size()==4,"lost flight endpoint");
        bool kept=after.back().model==9;expect(kept==g.caught,"event/actual catch mismatch");
        V target=kept?builder(recv,end,origin,seed).tip[g.receive]:after.back().pose.world+V{0,.064f*game::ballSize,0};
        for(float u:{.22f,.53f,.84f}){
            auto frame=sample(start+air*u);auto exact=mix(launch,target,u)+V{0,4.905f*air*air*u*(1-u),0};
            expect(frame.size()==4&&frame.back().model==9,"missing released snowball");
            pathError=std::max(pathError,len(frame.back().pose.world-exact));
        }
        if(kept){expect(len(after.back().pose.world-target)<.003f,"catch transfer detached");++catches;continue;}
        ++misses;if(i==0)++early;expect(after.back().model==18&&!after.back().shadow,"miss did not generate actual powder");
        auto& puff=after.back();puffGap=std::max(puffGap,flat(last.back().pose.world-puff.pose.world));
        groundGap=std::max(groundGap,std::abs(last.back().pose.world.y-.064f*game::ballSize)+std::abs(puff.pose.world.y));
        auto grow=sample(end+.06f),fade=sample(end+.23f),gone=sample(end+.33f);
        expect(grow.size()==4&&fade.size()==4&&gone.size()==3&&grow.back().model==18&&fade.back().model==18&&
               len(grow.back().pose.world-puff.pose.world)<1e-5f&&grow.back().scale>puff.scale&&fade.back().scale>grow.back().scale&&
               fade.back().opacity<grow.back().opacity&&grow.back().opacity>.75f,"powder not anchored, expanding and dispersing");
        auto wait=builder(recv,start-.58f,origin,seed),cut=builder(recv,start+.42f,origin,seed);
        for(float u:{.04f,.14f,.22f})for(auto boot:builder(recv,end+u,origin,seed).soles)
            shoeGap=std::min(shoeGap,std::abs(s.cam.project(boot).x-s.cam.project(puff.pose.world).x));
        drop=std::min(drop,head(wait).y-head(cut).y);
        dodge=std::min(dodge,flat(cut.pose.world-wait.pose.world));
        shooterMotion=std::max(shooterMotion,flat(builder(g.who,start+.42f,origin,seed).pose.world-builder(g.who,start-.58f,origin,seed).pose.world));
    }
    std::printf("32 seeds x first three throws: %d clean misses (%d openings), %d catches, %d new ground scoops (worst hand y %.3f m); fixed gravity path err %.5f m.\n",misses,early,catches,fresh,scoops,pathError);
    std::printf("Defender shifts >= %.3f m, head drop >= %.3f m; thrower travels <= %.3f m. Last ball to grounded puff %.4f m lateral, %.4f m vertical residual; impact >= %.1f px sideways from nearest boot.\n",dodge,drop,shooterMotion,puffGap,groundGap,shoeGap);
    expect(early==32&&catches>3&&fresh>60&&dodge>.24f&&drop>.14f&&shoeGap>4&&shooterMotion<.27f&&pathError<.0002f&&puffGap<.004f&&groundGap<.005f,"snowball fight staging/continuity");
}
}
int main(int argc,char** argv){try{
    bool quick=argc>1&&std::string(argv[1])=="quick",verbose=argc>1;
    Scene s{Story::Village,31,0,43,village31::camera};V origin=s.cam.ground(916,562);
    if(argc>1&&std::string(argv[1])=="fight"){rallyStudy(s,origin);return 0;}
    YardMeshes pack;
    std::printf("Plate 31 / packed Cast 0,1,9,18,30. 108 s at 60 Hz. Snow triangles %s; complete look, transfer and 12-throw fight.\n",quick?"diagnostic 3 Hz":"30 Hz through build, 15 Hz beyond");
    const V fire=s.cam.ground(155,576);int lit=0;for(unsigned i=0;i<256;i++){s.seed=i;auto f=visits(s).fire;
        if(f.z){expect(f.x==155&&f.y==576,"changed hearth registration");++lit;}}
    s.seed=43;
    float grip[6]{},when[6]{},skinGap=0,body=.046f,arm=body,hand=body,headStep=0,bodyStep=0,join=0,headWhen=0,bodyWhen=0,drift=0,groundLo=9,groundHi=-9,bootGap=9;
    float nearFire=99,traffic=99,separate=99,air=0,hipShift=0,forward=0,yawError=0,gameStack=99,launchGap=0,ballStep=0,bootWhen=0;
    auto otherLane=[&](V at){
        float nearest=99;
        // The entire straight centreline of each lane, including the return
        // trip, independent of courier seed and the two lantern ownerships.
        for(int n=0;n<3;n++){
            auto road=[&](float t){return n==2?village31::detail::parcelRoad(s.cam,t):village31::detail::road(s.cam,n,t);};
            V a=road(0).p,b=road(n==2?15:11).p,v=b-a;v.y=0;at.y=0;
            nearest=std::min(nearest,flat(at-a-v*sat(dot(at-a,v)/dot(v,v))));
        }return nearest;
    };
    int strikes[2][2]{},midSamples[2][2]{},contacts=0,flights=0,firm=0;
    float kneeLo[2]={180,180},kneeHi[2]{},gazeTime=0,scoop=9,ballBody=9,stanceLoad[2][2]{},stanceBend[2][2]{};
    float buildHead=0,buildChest=0,buildWaist=0;
    V lastHead[2]{},lastBody[2]{},lastBall{};std::vector<Draw> d;d.reserve(4);
    struct Edge{Vertex a,b;float rest;int seam;bool neck;};std::vector<Edge> joins[2];float seamExtension[2]{},seamWhen[2]{},neckStretch=0;Edge worstSeam{};int seamChild=0;
    for(int w=0;w<2;w++)for(const auto& group:pack.m[w].faces)for(auto f:group){
        int ix[]={f.a,f.b,f.c};for(int h=0;h<3;h++){
            auto a=pack.m[w].verts[ix[h]],b=pack.m[w].verts[ix[(h+1)%3]];
            int x=a.b[0],y=b.b[0];if(x>y)std::swap(x,y);
            bool neck=x==1&&y==2;
            // Separate actual neck skin from the sweater's shoulder yoke,
            // where the raised sleeve contributes a third skinning bone.
            for(auto& v:{a,b})for(int j=0;j<4;j++)if(v.w[j]>.005f&&v.b[j]>2)neck=false;
            if((x==0&&y==1)||(x==1&&y==2))joins[w].push_back({a,b,len(a.p-b.p),x,neck});
        }
    }
    std::ofstream csv("Proof\\Builders\\stride.csv");csv<<"child,time,foot,support,sole_y,hip_side,ankle_forward,knee_forward,hip_forward,ankle_y,knee_y,hip_y,shoulder_forward,shoulder_y\n";
    std::vector<Vertex> sole[2][2],boots[2];for(int w=0;w<2;w++)for(const auto& v:pack.m[w].verts){
        if(v.p.y<.14f)boots[w].push_back(v);
        if(v.p.y<town::joints[w][17].y+.012f)sole[w][v.p.x<0].push_back(v);
    }
    for(int i=0;i<=108*60;i++){
        float t=i/60.f;s.time=t;d.clear();snowyard::perform(s,d);expect(d.size()>=3&&d.size()<=4&&d[0].model==30&&d[1].model==0&&d[2].model==1,"lost or duplicated working cast");
        if(t>=40.5f)for(int k=0;k<6;k++){
            auto b=d[0].pose.bones[k];expect(len(b.offset)<1e-5f&&len(b.r.x-V{1,0,0})+len(b.r.y-V{0,1,0})+len(b.r.z-V{0,0,1})<1e-5f&&d[0].opacity==1,"finished snowman changed");
        }
        separate=std::min(separate,flat(d[1].pose.world-d[2].pose.world));
        for(int w=0;w<2;w++){
            auto r=snowyard::builder(w,t,origin,s.seed);auto j=snowyard::job(w,t);auto p=snowyard::piece(j.k,t);
            auto& m=town::joints[w];auto& b=r.pose.bones;
            V neck=m[2]+V{0,-.04f,0},head=r.world(b[2](m[2])),chest=r.world(b[1](m[1]));
            join=std::max({join,len(b[0](m[1])-b[1](m[1])),len(b[1](neck)-b[2](neck))});
            if(i%3==0)for(auto& e:joins[w]){float ext=len(skin(r,e.a)-skin(r,e.b))-e.rest;
                if(t<snowyard::gameStart&&!e.seam)buildWaist=std::max(buildWaist,ext);
                if(e.neck)neckStretch=std::max(neckStretch,ext);
                if(ext>seamExtension[e.seam]){seamExtension[e.seam]=ext;seamWhen[e.seam]=t;if(e.seam==1){worstSeam=e;seamChild=w;}}}
            if(i){float step=len(head-lastHead[w]);if(step>headStep){headStep=step;headWhen=t;}
                if(t<snowyard::gameStart){buildHead=std::max(buildHead,step);buildChest=std::max(buildChest,len(chest-lastBody[w]));}
                float step2=len(chest-lastBody[w]);if(step2>bodyStep){bodyStep=step2;bodyWhen=t;}}lastBody[w]=chest;lastHead[w]=head;
            if(j.grip>.999f)for(int h=0;h<2;h++){
                float e=len(r.tip[h]-origin-snowyard::palms(w,h,p,j.k));if(e>grip[j.k]){grip[j.k]=e;when[j.k]=t;}++firm;}
            if(i%(quick?20:t<43?2:4)==0)pack.clearance(r,origin,t,body,arm,hand,skinGap,verbose);
            traffic=std::min(traffic,otherLane(r.pose.world));
            nearFire=std::min(nearFire,flat(r.pose.world-fire));
            if(t>=43.1f&&t<=46.8f){
                V f=ry(r.pose.yaw)(b[2].r.z),dest=origin+V{0,1.08f,0}-head;float err=std::acos(std::clamp(dot(unit(f),unit(dest)),-1.f,1.f));
                yawError=std::max(yawError,err);gazeTime+=1/120.f;
            }
            if(i%(quick?12:3)==0){
                auto later=snowyard::builder(w,t+.012f,origin,s.seed);float left=9,right=-9;
                for(auto& v:boots[w]){auto q=r.local(skin(r,v));if(v.p.x>0)left=std::min(left,q.x);else right=std::max(right,q.x);}
                if(left-right<bootGap){bootGap=left-right;bootWhen=t;}
                for(int h=0;h<2;h++){
                    if(t>=snowyard::gameStart){
                        float clock=t-snowyard::gameStart;int n=int(clock/town::snow_game::exchange);
                        town::snow_game::Rally a(town::snow_game::yardPitch(origin,s.seed),n);
                        if(a.phase(w,clock-n*town::snow_game::exchange,h)>.51f)continue;
                    }else if(snowyard::shoe(w,h,t,origin).u>.58f)continue;
                    float low=99;
                    for(auto& v:sole[w][h]){V a=skin(r,v);low=std::min(low,a.y);drift=std::max(drift,len(skin(later,v)-a));}
                    groundLo=std::min(groundLo,low);groundHi=std::max(groundHi,low);++contacts;
                }
            }
            if(j.k==w&&j.grip>.999f&&(w?t>5.f&&t<12.f:t>1.3f&&t<7.7f)){
                for(int h=0;h<2;h++){int f=3+6*h;auto sf=snowyard::shoe(w,h,t,origin);
                    if(sf.u<.021f)++strikes[w][h];air=std::max(air,sf.at.y);
                    V u=b[f](m[f])-b[f+1](m[f+1]),v=b[f+2](m[f+2])-b[f+1](m[f+1]);
                    float angle=std::acos(std::clamp(dot(unit(u),unit(v)),-1.f,1.f))*180/pi;
                    kneeLo[w]=std::min(kneeLo[w],angle);kneeHi[w]=std::max(kneeHi[w],angle);
                    if(sf.u>.27f&&sf.u<.33f){
                        V hips=b[0]((m[3]+m[9])*.5f);hipShift=std::max(hipShift,hips.x*(h?-1.f:1.f));
                        forward=std::max(forward,b[1](m[2]).z-hips.z);
                        ++midSamples[w][h];stanceLoad[w][h]+=hips.x*(h?-1.f:1.f);stanceBend[w][h]+=angle;
                    }
                    if(i%2==0){
                        V an=b[f+2](m[f+2]),kn=b[f+1](m[f+1]),hp=b[f](m[f]),sh=r.shoulder(h);
                        csv<<w<<','<<t<<','<<h<<','<<(sf.u<.60f)<<','<<r.soles[h].y<<','<<b[0]((m[3]+m[9])*.5f).x<<','<<an.z<<','<<kn.z<<','<<hp.z<<','<<an.y<<','<<kn.y<<','<<hp.y<<','<<sh.z<<','<<sh.y<<'\n';
                    }
                }
            }
        }
        if(d.size()==4){
            expect(d[3].model==9||d[3].model==18,"unknown finale prop");auto at=d[3].pose.world;gameStack=std::min(gameStack,flat(at-origin));
            traffic=std::min(traffic,otherLane(at));
            nearFire=std::min(nearFire,flat(at-fire));float tm=t-snowyard::gameStart;int n=int(tm/town::snow_game::exchange);
            town::snow_game::Rally rally(town::snow_game::yardPitch(origin,s.seed),n);auto g=rally.b;
            float age=tm-n*town::snow_game::exchange-g.release;
            if(d[3].model==18){lastBall={};continue;}
            if(n==0&&age<-.8f)scoop=std::min(scoop,at.y);
            if(age>=0&&age<town::snow_game::flight(rally).duration){++flights;
                if(i%(quick?8:2)==0)for(int w=0;w<2;w++)ballBody=std::min(ballBody,pack.ballToChild(snowyard::builder(w,t,origin,s.seed),at,!g.caught&&w!=g.who));
            }
            else{
                auto holder=snowyard::builder(age<0?g.who:1-g.who,t,origin,s.seed);
                launchGap=std::max(launchGap,len(at-holder.tip[age<0?g.hand:g.receive]));
            }
            if(lastBall.y)ballStep=std::max(ballStep,len(at-lastBall));lastBall=at;
        }else lastBall={};
    }
    rallyStudy(s,origin);
    for(float t:{12.85f,38.85f,64.85f,90.85f}){
        s.time=t;d.clear();village31::perform(s,d);expect(d.size()==5,"village partners missing");
        auto a=village31::detail::resident(s,0,t),b=village31::detail::resident(s,1,t);V pin=d[2].pose.world;
        snowyard::perform(s,d);expect(d[2].model==10&&d[4].model==16&&d[5].model==30&&len(pin-a.tip[1])<.02f&&len(pin-b.tip[0])<.02f,"lantern exchange interrupted");
    }
    std::vector<Draw> sentinel(1);s.plate=11;snowyard::perform(s,sentinel);s.plate=31;s.story=Story::Quiet;snowyard::perform(s,sentinel);expect(sentinel.size()==1,"leaked onto another card");
    for(int k=0;k<6;k++){std::printf("Piece %d largest IK error %.4f m @ %.2fs; largest packed mitten surface gap %.4f m @ %.2fs (bone %d)\n",k,grip[k],when[k],pack.gapByPiece[k],pack.gapAt[k],pack.gapBone[k]);
        if(verbose){int w=k==1||k==3||k==4;auto r=snowyard::builder(w,when[k],origin,s.seed);
            for(int h=0;h<2;h++){V sh=r.shoulder(h),goal=r.local(origin+snowyard::palms(w,h,snowyard::piece(k,when[k]),k));std::printf("   shoulder %.3f %.3f %.3f target %.3f %.3f %.3f distance %.3f\n",sh.x,sh.y,sh.z,goal.x,goal.y,goal.z,len(sh-goal));}}}
    std::printf("%d full two-mitten samples; packed mitten-to-intended-surface gap <= %.4f m.\n",firm,skinGap);
    std::printf("Full-route packed triangle gaps (capped at .046 m): trunk/head/legs %.4f m, sleeves %.4f m, nonworking mittens %.4f m.\n",body,arm,hand);
    std::printf("%d loaded boot checks: skinned outsole lowest %.5f..%.5f m; max 12ms sole vertex drift %.5f m; boot edge gap %.4f m @ %.2fs.\n",contacts,groundLo,groundHi,drift,bootGap,bootWhen);
    std::printf("Rolling knee angles %.1f..%.1f / %.1f..%.1f deg; strike samples L/R %d/%d and %d/%d; maximum swing %.3f m, load-side hip offset %.3f m, shoulders forward %.3f m.\n",kneeLo[0],kneeHi[0],kneeLo[1],kneeHi[1],strikes[0][0],strikes[0][1],strikes[1][0],strikes[1][1],air,hipShift,forward);
    for(int w=0;w<2;w++)for(int h=0;h<2;h++){
        expect(midSamples[w][h]>8&&stanceLoad[w][h]/midSamples[w][h]>.010f,"missed support transfer");
        std::printf("Child %d %c mid-support: mean hip toward boot %.3f m, loaded knee angle %.1f deg.\n",w,h?'R':'L',stanceLoad[w][h]/midSamples[w][h],stanceBend[w][h]/midSamples[w][h]);}
    std::printf("60 Hz whole-route head/chest motion <= %.4f/%.4f m @ %.2f/%.2fs; hip/chest/neck attachment drift %.6f m.\n",headStep,bodyStep,headWhen,bodyWhen,join);
    std::printf("Indexed cross-seam edges (child 0/1: %zu/%zu): maximum extra skinned edge length at waist %.4f m, neck %.4f m, including shoulder yoke %.4f m @ %.2fs.\n",joins[0].size(),joins[1].size(),seamExtension[0],neckStretch,seamExtension[1],seamWhen[1]);
    if(verbose){std::printf("worst neck edge child%d bind length %.4f\n",seamChild,worstSeam.rest);for(auto p:{worstSeam.a,worstSeam.b})std::printf(" xyz %.3f %.3f %.3f weights %u:%.2f %u:%.2f %u:%.2f\n",p.p.x,p.p.y,p.p.z,p.b[0],p.w[0],p.b[1],p.w[1],p.b[2],p.w[2]);}
    std::printf("Builder centres >= %.3f m; village traffic >= %.3f m; both builders/ball to fire centre >= %.3f m (%d/256 lit).\n",separate,traffic,nearFire,lit);
    std::printf("Both admire %.2fs, gaze within %.1f deg of snowman's head. %d airborne samples; court ball to stack axis >= %.3f m; carried error %.6f, max frame travel %.3f m.\n",gazeTime,yawError*180/pi,flights,gameStack,launchGap,ballStep);
    std::printf("First scoop mitten height %.3f m; airborne sphere clearance to both packed faces, coats and lower bodies >= %.3f m.\n",scoop,ballBody);
    s.story=Story::Village;size_t draws=0;double us[2]{};
    for(int act=0;act<2;act++){auto tick=std::chrono::steady_clock::now();for(int sample=0;sample<2100;sample++){
        d.clear();s.time=act?55+sample/60.:sample/52.;snowyard::perform(s,d);draws+=d.size();
    }us[act]=std::chrono::duration<double>(std::chrono::steady_clock::now()-tick).count()*1e6/2100;}
    std::printf("CPU collection (2 x 2100 frames; excludes GPU) %.1f us build / %.1f us finale; %zu total draws. No runtime mesh/data allocation beyond output draws.\n",us[0],us[1],draws);
    expect(*std::max_element(grip,grip+6)<.008f&&skinGap<.002f,"construction contact");
    expect(body>.008f&&arm>.002f&&hand>.002f,"unintentional snowman contact");
    expect(groundLo>-.006f&&groundHi<.006f&&drift<.003f&&bootGap>.018f,"packed boots");
    // Slow rolling/assembly keeps its original limits. A slip onto the seat
    // has deliberately faster vertical travel than carrying the hat; still
    // bound its per-frame travel, attachment drift and packed sweater strain.
    expect(join<.0002f&&buildHead<.037f&&buildChest<.028f&&buildWaist<.025f&&headStep<.070f&&bodyStep<.057f&&!joins[0].empty()&&!joins[1].empty()&&seamExtension[0]<.038f&&seamExtension[1]<.040f&&neckStretch<.016f,"head/body discontinuity");
    expect(air>.012f&&air<.061f&&hipShift>.020f&&forward>.13f&&kneeLo[0]>35&&kneeLo[1]>35&&kneeHi[0]<155&&kneeHi[1]<155,"rolling gait");
    expect(separate>.70f&&traffic>.75f&&nearFire>3&&lit>0&&lit<256,"clear lanes");
    expect(gazeTime>3.5f&&yawError<.40f&&flights>260&&gameStack>1.1f&&launchGap<.0002f&&ballStep<.15f&&scoop<.10f&&ballBody>.025f,"finale continuity");
    std::puts("PASS. Four independent lantern handoffs remain attached; finished snowman held on every subsequent frame.");
}catch(std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}}
