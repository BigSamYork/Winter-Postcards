#pragma once
#include "../show_types.hpp"

namespace winter {
struct PhotoTree {unsigned model; Pose pose; float scale;};
inline PhotoTree photoTreeAt(const Camera& cam,unsigned model,float x,float y,float height){
    PhotoTree t{model,{},height};
    t.pose.world=cam.ground(x,y);
    t.pose.yaw=std::atan2(-t.pose.world.x,-t.pose.world.z);
    return t;
}
inline PhotoTree cathedralTree(const Camera& cam,int hand){
    return hand==0?photoTreeAt(cam,2,1137,568,1.78f):photoTreeAt(cam,3,518,545,1.50f);
}
inline PhotoTree cabinTree(const Camera& cam){return photoTreeAt(cam,1,731,556,1.28f);}
inline V cathedralLeader(const PhotoTree& t){
    // Position of the highest half-covered needle in the packed alpha map,
    // not the empty top of the rectangular donor crop.
    V tip=t.model==2?V{.01302f,.93359f,0}:V{.00629f,.91981f,0};
    return t.pose.world+ry(t.pose.yaw)(tip*t.scale);
}

// The two booleans opt the host postcard into woodland guest scenery.
// Native backdrop species only: do not put these trees on ice or in a canyon.
inline void photoTrees(const Scene&s,bool bearTrail,bool yetiTrail,std::vector<PhotoTree>&out){
    auto put=[&](unsigned model,float x,float y,float height){
        out.push_back(photoTreeAt(s.cam,model,x,y,height));
    };
    bool visit=bearTrail||yetiTrail||(s.plate==29&&(s.story==Story::Bears||s.story==Story::Yeti))||
        (s.plate==4&&(s.story==Story::Deer||s.story==Story::Yeti));
    if(!visit)return;
    if(s.plate==29){
        bool rally=s.story==Story::Snowballs;
        put(0,rally?202.f:584.f,545,1.56f);put(1,rally?1114.f:974.f,488,1.38f);
    }else if(s.plate==4){
        out.push_back(cathedralTree(s.cam,1));out.push_back(cathedralTree(s.cam,0));
    }else if(s.plate==2){
        // Alternate print of the cabin negative. Keep the trail opening clear.
        out.push_back(cabinTree(s.cam));
    }
}
}
