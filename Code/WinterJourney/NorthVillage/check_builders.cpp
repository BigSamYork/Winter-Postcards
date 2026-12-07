#include "build_snowman.hpp"
#include "../visits.hpp"
#include <cstdio>
using namespace winter;
int main(){
    Scene s{Story::Village,31,0,43,village31::camera};V origin=s.cam.ground(916,562);
    float error[6]{},when[6]{},separation=100,fireGap=100,previous[2]{},peak=0;bool gotFire=false,noFire=false;
    for(unsigned key=0;key<256;key++){s.seed=key;auto f=visits(s).fire;
        if(f.z>0){gotFire=true;fireGap=len(origin-s.cam.ground(f.x,f.y));}else noFire=true;}
    for(int i=0;i<60*90;i++){
        s.time=i/60.;std::vector<Draw> d;snowyard::perform(s,d);if(d.size()!=3)return 1;
        separation=std::min(separation,len(d[1].pose.world-d[2].pose.world));
        for(int w=0;w<2;w++){
            auto a=snowyard::builder(w,float(s.time),origin);auto j=snowyard::job(w,float(s.time));auto p=snowyard::piece(j.k,float(s.time));
            if(j.grip>.999f)for(int h=0;h<2;h++){
                float e=len(a.tip[h]-origin-snowyard::palms(w,h,p,j.k));
                if(e>error[j.k]){error[j.k]=e;when[j.k]=float(s.time);}
            }
            float ht=a.pose.bones[2](town::joints[a.id][2]).y;
            if(i)peak=std::max(peak,std::abs(ht-previous[w]));previous[w]=ht;
        }
        if(i>43*60)for(int k=0;k<6;k++){
            V dest=d[0].pose.bones[k](snowyard::pins[k]);if(len(dest-snowyard::pins[k])>.0001f)return 1;
        }
    }
    float largest=0;for(int k=0;k<6;k++){largest=std::max(largest,error[k]);std::printf("Piece %d worst grip %.4fm at %.2fs\n",k,error[k],when[k]);}
    std::printf("Builder centres %.3fm apart; max 60 Hz head step %.3fm; completed snowman/fire gap %.3fm, both optional states %d/%d\n",separation,peak,fireGap,int(gotFire),int(noFire));
    return largest>.027f||peak>.055f||separation<.56f||fireGap<5.f||!gotFire||!noFire;
}
