#include "village.hpp"
#include <cstdio>
using namespace winter;
namespace vp=winter::village_pose;
int main(){
    Scene s{Story::Market,25,0,0,{355,990,1.60f}};V shop=s.cam.ground(693,478);
    float least=100,when=0;unsigned worst=0;int pair[2]{},overlap=0,total=0;
    for(unsigned seed:{0u,1u,2u,3u,5u,10u,17u,31u,43u,63u})for(int tick=0;tick<168*32;tick++){
        s.seed=seed;s.time=tick/32.;vp::FairRound round(s);
        std::array<vp::Customer,3> a;
        for(int i=0;i<3;i++)a[i]=vp::customer(s,shop,round,i);
        for(int i=0;i<3;i++)for(int j=0;j<i;j++){
            if(round.t<a[i].enter||round.t>=a[i].end||round.t<a[j].enter||round.t>=a[j].end)continue;
            V x=a[i].d.pose.world,y=a[j].d.pose.world;
            auto px=s.cam.project((x+y)*.5f);if(px.x< -40||px.x>1320)continue;
            float dist=len(x-y);++total;if(dist<.68f)++overlap;
            if(dist<least){least=dist;when=float(s.time);worst=seed;pair[0]=j;pair[1]=i;}
        }
    }
    std::printf("Market: %d simultaneous on-camera pair samples, %d within .68 m, minimum centre spacing %.4f m (seed %u, t %.4f, shoppers %d/%d)\n",
                total,overlap,least,worst,when,pair[0],pair[1]);
    return overlap||total<1000;
}
