#include "cast.hpp"
#include <cstdio>
using namespace winter;
int main(){
    Scene s{Story::Gifts,11,0,43,{344,960,2.03f}};town::ParcelVisit story(s);
    float previousGap=100,peakStep=0,low=100,receive=0,pickup=0,worstTime=0;std::array<V,2> prev{};
    for(int frame=0;frame<=44*120;++frame){
        float t=frame/120.f;s.time=t;std::vector<Draw> items;story.draw(items);
        auto a=story.body(0,t),b=story.body(1,t);auto boxes=story.parcels(a,b,t);
        story.hands(a,0,t,boxes);story.hands(b,1,t,boxes);
        if(t>=13.8f&&t<=14.5f)receive=std::max({receive,len(a.tip[0]-story.handle(boxes[1],false,0)),
            len(b.tip[0]-story.handle(boxes[1],true,0)),len(b.tip[1]-story.handle(boxes[1],true,1))});
        if(t>=10.05f&&t<12.55f)for(int k=0;k<2;k++){
            float err=std::max(len(a.tip[k]-story.surface(0,k,boxes[0],false,0)),len(b.tip[k]-story.surface(1,k,boxes[1],true,-.12f)));
            if(err>pickup){pickup=err;worstTime=t;}
        }
        float gap=len(a.pose.world-b.pose.world);
        if(t<6.40f&&gap>previousGap+.0002f)return 1;
        previousGap=gap;
        for(int k=0;k<2;k++){
            V p=items[2+k].pose.world;
            if(frame)peakStep=std::max(peakStep,len(p-prev[k]));
            low=std::min(low,p.y);prev[k]=p;
        }
        if(frame==1200||frame==1228||frame==1668||frame==1800||frame==5160){
            printf("%.2fs, positions %.2f / %.2f px, parcel origins (y): %.3f / %.3f, closest helper palm to high parcel %.3fm, owner %.3fm\n",
                t,s.cam.project(a.pose.world).x,s.cam.project(b.pose.world).x,prev[0].y,prev[1].y,
                std::min(len(b.tip[0]-prev[1]),len(b.tip[1]-prev[1])),std::min(len(a.tip[0]-prev[1]),len(a.tip[1]-prev[1])));
        }
    }
    float outside0=s.cam.project(story.route(0,44).p).x,outside1=s.cam.project(story.route(1,44).p).x;
    printf("Worst parcel displacement per 120-Hz frame %.4fm; lowest %.3fm; final x %.1f / %.1f\n",peakStep,low,outside0,outside1);
    printf("Pickup contact error %.4fm at %.2fs; overlapping handoff grip error %.4fm.\n",pickup,worstTime,receive);
    return low<-.001f||peakStep>.055f||outside0>-40||outside1<1320||pickup>.025f||receive>.012f;
}
