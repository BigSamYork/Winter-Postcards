#include "../Cast/cast.hpp"
#include "../Village/village.hpp"
#include <iostream>
using namespace winter;

int main(){
    // Independent conservative trace of the photographed asphalt edges. The
    // near junction extends across the image only below its rounded kerbs.
    constexpr float rows[][3]={{368,604,625},{390,552,678},{415,494,741},{450,423,833},
        {487,352,914},{521,281,1000},{540,218,1089},{554,0,1192},{565,0,1280},{650,0,1280}};
    int total=0,bad=0;float worst=0;int branches[2][2]{};
    for(unsigned seed:{0u,2u,17u,43u})for(auto story:{Story::Santa,Story::Lantern,Story::Gifts,Story::Market}){
        bool market=story==Story::Market;Scene s{story,market?25:11,0,seed,market?Camera{355,990,1.6f}:Camera{344,960,2.03f}};
        for(int i=0;i<180*24;i++){
            s.time=i/24.;std::vector<Draw> d;if(market)village(s,d);else town::perform(s,d);
            for(auto& a:d){
                if(market){if(a.group!=Group::Village||(a.model!=village_art::PineBuyer&&a.model!=village_art::Guest&&a.model!=village_art::DriverActor))continue;}
                else if(a.group!=Group::Cast||a.model>8)continue;
                for(int k=0;k<2;k++){
                    V foot=market?a.pose.soles[k]:a.pose.bones[5+6*k](town::joints[a.model][17+k]);
                    V p=s.cam.project(a.pose.world+ry(a.pose.yaw)(foot*a.scale));
                    if(p.x<0||p.x>1279||p.y>599)continue;
                    size_t j=1;while(j+1<std::size(rows)&&p.y>rows[j][0])++j;
                    float f=sat((p.y-rows[j-1][0])/(rows[j][0]-rows[j-1][0]));
                    float left=mix(rows[j-1][1],rows[j][1],f),right=mix(rows[j-1][2],rows[j][2],f);
                    float miss=std::max({left-p.x,p.x-right,368-p.y,0.f});++total;
                    if(miss>0){++bad;if(miss>worst){worst=miss;if(bad<10)std::cout<<"Off road "<<s.plate<<" at "<<s.time<<" sole "<<p.x<<","<<p.y<<" miss "<<miss<<"\n";}}
                    if(p.y>564){if(p.x<200)++branches[market][0];if(p.x>1080)++branches[market][1];}
                }
            }
        }
    }
    std::cout<<"Road-only study: "<<total<<" projected soles, "<<bad<<" outside the traced street, max excursion "<<worst<<" px. Near cross-street left/right samples: Avenue "<<branches[0][0]<<"/"<<branches[0][1]<<", market "<<branches[1][0]<<"/"<<branches[1][1]<<".\n";
    return bad||total<100000||std::min({branches[0][0],branches[0][1],branches[1][0],branches[1][1]})<100;
}
