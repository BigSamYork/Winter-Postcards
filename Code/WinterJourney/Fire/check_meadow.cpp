#include "../Wildlife/wildlife.hpp"
#include "../visits.hpp"
#include <cstdio>
using namespace winter;
struct Box{
    V lo{100,0,100},hi{-100,0,-100};
    void add(V p){lo.x=std::min(lo.x,p.x);hi.x=std::max(hi.x,p.x);lo.z=std::min(lo.z,p.z);hi.z=std::max(hi.z,p.z);}
    float gap(V p)const{return std::hypot(std::max({lo.x-p.x,p.x-hi.x,0.f}),std::max({lo.z-p.z,p.z-hi.z,0.f}));}
};
int main(){
    Camera c{245,1030,1.96f};Box pads[2];
    for(int k=0;k<2;k++)for(float x:k?std::array<float,2>{647,712}:std::array<float,2>{166,275})
        for(float y:k?std::array<float,2>{370,384}:std::array<float,2>{388,397})
            for(int i:{-1,1})for(int j:{-1,1}){float sz=.39f*(y-245)/211.f;pads[k].add(c.ground(x+i*124*sz,y+j*38*sz));}
    float smallest=100,trees=100;int samples=0;unsigned offers=0;
    for(unsigned seed=0;seed<4096;seed++){
        V f=visits({Story::Yeti,29,0,seed,c}).fire;if(f.z<=0)continue;++offers;
        bool west=f.x<400;
        if(f.y>(west?397.f:384.f)||f.y<(west?388.f:370.f)||f.x>(west?275.f:712.f)||f.x<(west?166.f:647.f))return 1;
    }
    for(auto b:pads)for(bool court:{false,true}){
        for(int hand:{0,1})trees=std::min(trees,b.gap(meadowTree(c,hand,court).pose.world));
        for(auto p:{V{449,419,0},V{688,337,0},V{790,315,0},V{209,344,0},V{826,372,0}})
            trees=std::min(trees,b.gap(c.ground(p.x,p.y)));
    }
    for(unsigned seed:{0u,1u,20u,23u,43u,71u})for(bool cross:{false,true})for(bool court:{false,true})
        for(auto st:{Story::Bears,Story::Deer,Story::Yeti}){
            for(int i=0;i<=(cross?40:140)*16;i++){
                Scene s{st,29,i/16.,seed,c,cross,court};std::vector<Draw> d;wildlife(s,d);
                for(auto& a:d)for(int j=0;j<15;j++){
                    V bind=fauna::rigs[a.model][j],p=a.pose.world+ry(a.pose.yaw)(a.pose.bones[j](bind)*a.scale);
                    for(auto b:pads)smallest=std::min(smallest,b.gap(p)-.38f*a.scale);
                    ++samples;
                }
            }
        }
    std::printf("%u/4096 meadow hearths; closest mapped trunk to hearth envelope %.3f m; %d posed wildlife joint envelopes, minimum ring clearance %.3f m\n",offers,trees,samples,smallest);
    return smallest<.18f||trees<.8f||offers<1000;
}
