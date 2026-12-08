#include "work.hpp"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
using namespace workshop;
struct Vertex {V p,n;float uv[2],w[4];uint8_t b[4];};
struct Model {Bind bind;std::vector<Vertex> vertices;};
std::array<Model,2> models(){
    std::ifstream f("Build\\workshop.pak",std::ios::binary);f.exceptions(std::ios::failbit|std::ios::badbit);
    auto rd=[&](auto* p,size_t n){f.read((char*)p,n*sizeof(*p));};auto u=[&](){uint32_t n;rd(&n,1);return n;};
    f.seekg(8);for(unsigned n=u();n--;){auto bytes=u();f.seekg(bytes,std::ios::cur);}
    std::array<Model,2> ret;
    for(auto& m:ret){rd(m.bind.data(),19);for(unsigned n=u();n--;){
        unsigned nv=u(),ni=u();u();u();u();std::vector<Vertex> v(nv);rd(v.data(),nv);f.seekg(ni*4,std::ios::cur);
        for(auto& vert:v){int b=vert.b[0];if(b<=5||(b>=9&&b<=11))m.vertices.push_back(vert);}
    }}
    return ret;
}
int main(int argc,char** argv){
    auto cast=models();int bad=0;float worst=0,hookErr=0,carryErr=0,errors[15]{},extras[14]{},lamps[14]{},toeGap=0,crownGap=0,transfer=0,jump=0;int lastBin=-1;
    std::array<Bind,2> bind{cast[0].bind,cast[1].bind};std::array<Elf,2> prev{};
    if(argc>1&&std::string(argv[1])=="--festoon"){
        for(auto& f:festoons){
            for(float b:{1.23f,2.4f,3.65f}){
                float clock=f.start+b;std::array<Elf,2> crew;poses(bind,clock,crew);
                auto& e=crew[f.who];auto& j=bind[f.who];auto target=sewPoint(f,clock);
                std::cout<<f.who<<"/"<<f.order<<" beat "<<b<<" hand "<<e.hand<<" err "<<e.reachError<<" excess [";
                for(int k=0;k<2;k++){int arm=6+6*k;V d=ry(-e.pose.yaw)(tree+target-e.pose.world)-e.pose.bones[1](j[arm]);
                    std::cout<<len(d)-len(j[arm+1]-j[arm])-len(j[arm+2]-j[arm+1])-.047f<<" ";}
                auto d=e.hands[e.hand]-target;std::cout<<"] local xyz needed correction "<<d.x<<","<<d.y<<","<<d.z<<"\n";
            }
        }return 0;
    }
    if(argc>1&&std::string(argv[1])=="--motion"){
        float at=argc>2?float(std::atof(argv[2])):52.58f;int w=argc>3?std::atoi(argv[3]):1;
        auto out=[](V v){std::cout<<v.x<<","<<v.y<<","<<v.z<<" ";};
        for(int i=-5;i<6;i++){
            float c=at+i/60.f,t=blockingTime(c);std::array<Elf,2> crew;poses(bind,c,crew);auto& e=crew[w];auto m=layout(t,w);
            std::cout<<c<<" block "<<t<<" mark ";out(m.p);std::cout<<"yaw "<<m.angle<<" feet ";out(e.feet[0]);out(e.feet[1]);
            std::cout<<"hands ";out(e.hands[0]);out(e.hands[1]);std::cout<<" desired ";out(e.desired[0]);out(e.desired[1]);
            for(int k=0;k<2;k++){int arm=6+k*6;V sh=e.pose.world-tree+ry(e.pose.yaw)(e.pose.bones[1](bind[w][arm]));
                std::cout<<"shoulder->rung ";out(ry(-e.pose.yaw)(e.desired[k]-sh));}std::cout<<"\n";
        }return 0;
    }
    if(argc>1&&std::string(argv[1])=="--reach"){
        for(int i=0;i<14;i++){auto s=stations[i];int w=worker(i);
            for(float b:{1.50f,3.54f,4.87f}){
                if(b<2&&i%7<2)continue;
                std::array<Elf,2> crew;poses(bind,visitStart(s.visit)+b,crew);
                auto& e=crew[w];auto& j=bind[w];V target=b<2?s.glass:b<4?s.first:s.last;
                std::cout<<i<<" beat "<<b<<" hand "<<e.hand<<" misses ";
                for(int k=0;k<2;k++){int arm=6+6*k;V d=ry(-e.pose.yaw)(tree+target-e.pose.world)-e.pose.bones[1](j[arm]);
                    std::cout<<len(d)-len(j[arm+1]-j[arm])-len(j[arm+2]-j[arm+1])-.047f<<" ("<<d.x<<","<<d.y<<","<<d.z<<") ";}
                std::cout<<"\n";
            }
        }return 0;
    }
    float jumpTime=0,footJump=0,footTime=0,braceErr=0,supportErr=0,supportTime=0,stitchErr=0,soleY=0,soleTime=0;int jumpWho=0,footWho=0,supportWho=0,supportHand=0,soleWho=0;
    bool onlyFloor=argc>1&&std::string(argv[1])=="--floor-mesh";
    for(int frame=0;frame<cycle*60;frame++){
        float clock=frame/60.f,t=blockingTime(clock);auto l=ladder(t);
        if(onlyFloor&&(clock<beforeStop(24)-1||clock>showTime(24)+1))continue;
        std::array<Elf,2> crew;auto posesNow=poses(bind,clock,crew);
        if(t<=70||(t>=89&&t<=164))crownGap=std::max(crownGap,len(l.at(length)-hooks[14]));
        if(elfJobs==15&&t>127.85f&&t<128.55f)
            transfer=std::max(transfer,len(crew[0].hands[starHand(0)]+V{0,.05f,0}-crew[1].hands[starHand(1)]));
        for(int who=0;who<2;who++){
            auto& m=cast[who];auto& e=crew[who];int i=visitStation(clock,who);
            for(V foot:e.feet)if(foot.y<soleY){soleY=foot.y;soleTime=clock;soleWho=who;}
            if(frame&&(!onlyFloor||clock>beforeStop(24)-1))for(int k=0;k<2;k++){float d=len(e.hands[k]-prev[who].hands[k]);if(d>jump){jump=d;jumpTime=clock;jumpWho=who;}
                d=len(e.feet[k]-prev[who].feet[k]);if(d>footJump){footJump=d;footTime=clock;footWho=who;}}
            if(i>=0){
                auto& s=stations[i];float age=clock-visitStart(s.visit);V hand=e.hands[e.hand];
                if(i%7>=2&&age>=1.34f&&age<1.68f)extras[i]=std::max(extras[i],len(hand-s.glass));
                if(age>=3.34f&&age<3.55f)lamps[i]=std::max(lamps[i],len(hand-s.first));
                if(age>=4.73f&&age<5.08f)lamps[i]=std::max(lamps[i],len(hand-s.last));
                if(age>=3.56f&&age<4.90f){
                    auto wire=posesNow[2].bones[i+2];
                    lamps[i]=std::max(lamps[i],len(wire.offset-s.first));
                    lamps[i]=std::max(lamps[i],len(wire({len(s.last-s.first),0,0})-hand));
                }
            }else if(int s=sewing(clock,who);s>=0){
                auto& f=festoons[s];float age=clock-f.start;
                if(age>=1.12f&&age<3.81f)stitchErr=std::max(stitchErr,e.reachError);
                if(age>=1.35f&&age<3.69f){auto& cable=posesNow[2].bones[8+who*7];
                    stitchErr=std::max(stitchErr,len(cable.offset-f.first));
                    stitchErr=std::max(stitchErr,len(cable({len(f.last-f.first),0,0})-e.hands[e.hand]));}
            }else if(e.active>=0&&e.active<elfJobs&&t-schedule[e.active]>=2.48&&t-schedule[e.active]<3.17){
                errors[e.active]=std::max(errors[e.active],e.reachError);hookErr=std::max(hookErr,e.reachError);}
            if((t>=70&&t<=89)||t>=164)for(int k=0;k<2;k++)
                carryErr=std::max(carryErr,len(e.hands[k]-l.at(k?.67f:.89f,who?-.15f:.15f,.01f)));
            if((who&&t>=33&&t<=65)||(!who&&t>=92&&t<=dismount-.8f&&!(elfJobs==15&&t>=122&&t<=136)))
                for(int k=0;k<2;k++)braceErr=std::max(braceErr,len(e.hands[k]-l.at(k?.67f:.89f,who?-.15f:.15f,.010f)));
            float level=workLevel(clock,t,who);
            if(onLadder(t,who)&&level>=1.f)
                for(int k=0;k<2;k++)if(k!=e.hand||e.active<0){
                    if(elfJobs==15&&who&&t>=125&&t<=143.45f&&k==starHand(who))continue;
                    float n=std::floor(level),f=ease(2*(level-n)-(1-k));
                    if(f>0&&f<1)continue;
                    V socket=l.at(rung*std::min(n+f+4,12.f),k?.116f:-.116f,.018f);
                    float err=len(e.hands[k]-socket);
                    if(err>supportErr){supportErr=err;supportTime=clock;supportWho=who;supportHand=k;}
                }
            if(argc==1)continue;
            Rot turn=ry(e.pose.yaw);V base=e.pose.world-tree-l.pose.offset;
            float peak=0;int limb=-1;V point{};
            float gap[2]={100.f,100.f};
            for(auto& v:m.vertices){
                V p{};for(int k=0;k<4;k++)if(v.w[k])p=p+e.pose.bones[v.b[k]](v.p)*v.w[k];
                p=base+turn(p);V q{dot(p,l.pose.r.x),dot(p,l.pose.r.y),dot(p,l.pose.r.z)};
                for(int k=0;k<2;k++)if(v.b[0]==5+6*k&&std::abs(q.x)<.16f){
                    int r=int(std::round(level));gap[k]=std::min(gap[k],std::hypot(q.y-r*rung,q.z)-.014f);
                }
                if(std::abs(q.z)>.027f||std::abs(q.x)>.178f||q.y<.001f||q.y>length-.06f)continue;
                float depth=.023f-.007f*q.y/length-std::hypot(std::abs(q.x)-.15f,q.z);
                int r=int(std::round(q.y/rung));
                if(r>=1&&r<=12&&std::abs(q.x)<.16f)depth=std::max(depth,.014f-std::hypot(q.y-r*rung,q.z));
                if(depth>peak){peak=depth;limb=v.b[0];point=q;}
            }
            if(onLadder(t,who)&&level>=1.f&&level==std::floor(level))for(float g:gap)toeGap=std::max(toeGap,g);
            if(peak>.0025f){
                bad++;if(int(t)*2+who!=lastBin){
                    if(bad<35||peak>worst+.0001f)std::cout<<"contact "<<clock<<" elf "<<who<<" joint "<<limb<<" xyz "<<point.x<<" "<<point.y<<" "<<point.z<<" penetration "<<peak<<"\n";lastBin=int(t)*2+who;
                }
            }
            worst=std::max(worst,peak);
        }
        prev=crew;
    }
    for(int k=0;k<elfJobs;k++){
        std::cout<<"Hook "<<k<<": original "<<errors[k];if(k<14)std::cout<<", middle "<<extras[k]<<", cable "<<lamps[k];
        std::cout<<" m\n";
    }
    float lampErr=*std::max_element(lamps,lamps+14),glassErr=*std::max_element(extras,extras+14);
    std::cout<<"At 60 Hz, body frames >2.5mm inside ladder "<<bad<<", penetration "<<worst<<", planted boot/rung surface gap "<<toeGap
        <<", original glass "<<hookErr<<", additional glass "<<glassErr<<", cable "<<lampErr<<", carry "<<carryErr
        <<", ladder/crown "<<crownGap<<", handoff "<<transfer<<", maximum hand step "<<jump<<" (m), at "<<jumpTime<<"s elf "<<jumpWho
        <<", foot step "<<footJump<<" at "<<footTime<<"s elf "<<footWho<<"; brace "<<braceErr<<"; free-hand rung "<<supportErr
        <<" at "<<supportTime<<"s elf/hand "<<supportWho<<"/"<<supportHand<<"; new festoon peg/palm/path "<<stitchErr
        <<" m; minimum sole "<<soleY<<" at "<<soleTime<<" s elf "<<soleWho<<".\n";
    return bad||soleY<-.001f||stitchErr>.005f||hookErr>.005f||glassErr>.005f||lampErr>.005f||carryErr>.005f||braceErr>.005f||supportErr>.005f||crownGap>.001f||transfer>.005f||toeGap>.005f||jump>.10f||footJump>.075f;
}
