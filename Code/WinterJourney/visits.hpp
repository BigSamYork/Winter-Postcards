#pragma once
#include "route.hpp"

namespace winter {
enum class Guest {None,Bears,Deer,Yeti,Elves,Nativity,Cutter,Sled};
struct Visits{
    Guest cast=Guest::None;
    V fire{}; // x, y in the active picture, scale of the original hearth
    bool owl=false;
};
inline Visits visits(const Scene& s){
    Visits v;
    if(s.story==Story::Elves||s.story==Story::Rink||s.story==Story::Sleigh||s.story==Story::Peek)return v;
    auto ticket=shuffleKey(s.seed^0x379df781u);auto place=shuffleKey(s.seed^0x79e23b5du);
    if((place%100)<38){
        bool left=(place&256)!=0;
        switch(s.plate){
        case 29:v.fire={left?230.f:1043.f,left?457.f:451.f,.39f};break;
        case 2:v.fire={716,581,.23f};break;
        case 26:v.fire={643,425,.29f};break;
        case 4:if(s.story==Story::Snowman)v.fire={555,546,.31f};break;
        case 16:v.fire={1090,517,.26f};break;
        }
    }
    auto sky=shuffleKey(s.seed^0x83ed2781u);
    bool open=s.plate==1||s.plate==2||s.plate==12||s.plate==19||s.plate==20||s.plate==23;
    v.owl=open&&(sky%13==0)&&s.story!=Story::Owl;
    if(ticket%100>=54)return v;
    Guest pool[8];unsigned count=0;
    auto add=[&](Guest g){pool[count++]=g;};
    if(s.plate==2||s.plate==29||s.plate==26||s.plate==4){
        if(s.story!=Story::Deer&&s.story!=Story::Bears){add(Guest::Deer);add(Guest::Bears);}
        if(s.story!=Story::Yeti)add(Guest::Yeti);
    }
    if(s.plate==29||s.plate==26||(s.plate==4&&s.story==Story::Snowman)){add(Guest::Elves);}
    if(s.plate==29||s.plate==26||s.plate==2){add(Guest::Nativity);}
    if((s.plate==24&&s.story==Story::Express)||(s.plate==29&&s.story==Story::Snowballs)){add(Guest::Cutter);add(Guest::Sled);}
    if(count)v.cast=pool[shuffleKey(ticket)%count];
    if(s.plate==2&&v.cast!=Guest::None)v.fire={}; // one narrow patch of approved snow
    return v;
}
inline bool isAnimal(Guest g){return g==Guest::Deer||g==Guest::Bears||g==Guest::Yeti;}
inline V trailMark(int plate){
    switch(plate){
    case 2:return {720,582,.81f};
    case 4:return {865,522,.63f};
    case 26:return {818,434,.58f};
    case 29:return {753,445,.62f};
    default:throw std::runtime_error("Missing background wildlife trail");
    }
}
inline float arrivalClock(const Scene& s){
    return float(s.time)-(3.5f+float(shuffleKey(s.seed^0x462ac55u)%43)*.1f);
}
inline V stageMark(int plate,Guest g){
    switch(plate){
    case 2:return {724,583,.126f};
    case 4:return {624,519,.32f};
    case 26:return g==Guest::Elves?V{810,418,.41f}:V{673,414,.33f};
    default:return g==Guest::Elves?V{370,407,.35f}:V{947,424,.31f};
    }
}
inline void moveStage(std::vector<Draw>& draws,size_t first,V origin,V dest,float scale){
    for(size_t i=first;i<draws.size();i++){
        auto& d=draws[i];d.pose.world=dest+(d.pose.world-origin)*scale;d.scale*=scale;
    }
}
}
