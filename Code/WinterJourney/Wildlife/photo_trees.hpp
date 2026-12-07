#pragma once
#include "../show_types.hpp"

namespace winter {
struct PhotoTree {unsigned model; Pose pose; float scale;};

// The two booleans opt the host postcard into woodland guest scenery.
// Native backdrop species only: do not put these trees on ice or in a canyon.
inline void photoTrees(const Scene&s,bool bearTrail,bool yetiTrail,std::vector<PhotoTree>&out){
    auto put=[&](unsigned model,float x,float y,float height){
        PhotoTree t{model,{},height};
        t.pose.world=s.cam.ground(x,y);
        t.pose.yaw=std::atan2(-t.pose.world.x,-t.pose.world.z);
        out.push_back(t);
    };
    bool visit=bearTrail||yetiTrail||(s.plate==29&&s.story==Story::Bears)||(s.plate==4&&s.story==Story::Deer);
    if(!visit)return;
    if(s.plate==29){
        bool rally=s.story==Story::Snowballs;
        put(0,rally?202.f:584.f,545,1.56f);put(1,rally?1114.f:974.f,488,1.38f);
    }else if(s.plate==4){
        put(3,518,545,1.50f);put(2,1137,568,1.78f);
    }else if(s.plate==2){
        // Alternate print of the cabin negative. Keep the trail opening clear.
        put(1,780,586,1.28f);
    }
}
}
