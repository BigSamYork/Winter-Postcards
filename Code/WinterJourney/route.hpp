#pragma once
#include "visits.hpp"
#include "../GlacierElves/work.hpp"
#include <deque>
#include <random>

namespace winter {
struct Card{Story story;int plate;uint32_t seed=0;};
inline int setting(int plate){if(plate==2||plate==29)return 2;if((plate>=5&&plate<=9)||plate==15)return 5;return plate;}
inline const char* title(Story s){
    constexpr const char* names[]={"Winter postcard","Polar night","Reindeer crossing","Snowball meadow","Mountain visitor","Santa's walk","Santa's flight","Peppermint market","A wreath for the door","Evergreen Express","Horse-drawn cutter","Sledding hill","A quiet Nativity","Snowy owl","Wishing tree snowman","Ribbon Rink","Glacier Elves","Lantern walk","Rooftop visitor","The parcel courier","Lantern pond","Lantern Village","Skating on Superior Shore"};
    return names[int(s)];
}
class Route {
    uint32_t key,index=0,round=0;int previous=-1;std::vector<Card> deck;
    void deal(){
        int canyon[]={5,6,7,8,9,15};int vista[]={1,3,10,12,14,16,17,18,19,20,21};
        uint32_t r=round++;
        deck={{Story::Bears,23},{Story::Deer,4},{Story::Snowballs,29},{Story::Santa,11},
              {Story::Rink,13},{Story::Elves,22},{Story::Express,24},{Story::Market,25},
              {Story::Wreath,28},{Story::Cutter,26},{Story::Sled,26},{Story::Snowman,4},
              {Story::Nativity,4},{Story::Gifts,11},{Story::Sleigh,5},{Story::Owl,14},{Story::Lantern,11},
              {Story::Quiet,canyon[(r+key%6)%6]},{Story::Quiet,vista[(r*3+key%11)%11]},
              {Story::Quiet,vista[(r*3+key%11+3)%11]},{Story::Quiet,vista[(r*3+key%11+7)%11]},
              {Story::Quiet,2},{Story::Quiet,20},{Story::Quiet,19},{Story::Pond,30},{Story::Village,31},{Story::ShoreSkate,20}};
        if(r%2==0)deck.push_back({Story::Yeti,29});
        if(r%2==1)deck.push_back({Story::Bears,29}); // Treeline visit, not trees on the Arctic sea ice.
        if(r%2==1)deck.push_back({Story::Peek,21});
        std::mt19937 rng(shuffleKey(key^r));
        do{std::shuffle(deck.begin(),deck.end(),rng);
            if(!r)std::iter_swap(deck.end()-1,std::find_if(deck.begin(),deck.end(),[](Card c){return c.story==Story::Bears;}));
        }while(setting(deck.back().plate)==previous||std::adjacent_find(deck.begin(),deck.end(),[](Card a,Card b){return setting(a.plate)==setting(b.plate);})!=deck.end());
    }
public:
    explicit Route(uint32_t seed):key(seed){}
    Card next(){if(deck.empty())deal();auto c=deck.back();deck.pop_back();previous=setting(c.plate);c.seed=shuffleKey(key+(++index)*0x9e3779b9u);return c;}
};
struct Playing{Card card;double clock=0,holdAge=0;double bearStart=-1,yetiStart=-1;};
struct JourneyClock{
    static constexpr double fadeSeconds=3.2;
    static constexpr double elfStarSeated=workshop::showTime(176.65f),elfFarewell=elfStarSeated+30.;
    Route route;Playing now{},incoming{};bool fading=false;double phase=0,weather=0,elfBookmark=0;
    int settingSeconds=-1;uint32_t key,visit=0,elfPlot=0;bool bearPending=false,yetiPending=false;
    explicit JourneyClock(uint32_t seed):route(seed),key(seed){now=play(route.next());}
    Playing play(Card c)const{
        if(c.story==Story::Elves)c.seed=shuffleKey(key^0xf1a2d4cbu^elfPlot);
        double time=c.story==Story::Elves?elfBookmark:c.story==Story::Rink?c.seed%125:0.;
        return {c,time,0};
    }
    double hold()const{
        if(now.card.story==Story::Elves)return now.holdAge+std::max(0.,elfFarewell-now.clock);
        if(settingSeconds>0)return settingSeconds;
        if(!settingSeconds)return 60+now.card.seed%61;
        if(now.card.plate==21&&visits({now.card.story,21,0,now.card.seed,{}}).owl)return 26.;
        switch(now.card.story){
        case Story::Quiet:return 19+now.card.seed%19;
        case Story::Peek:return 12;case Story::Sleigh:return 41;
        case Story::Rink:return 76+now.card.seed%19;
        case Story::Village:return 70+now.card.seed%11; // Admire the snowman, then play beyond it.
        default:return 48+now.card.seed%32;}
    }
    void cue(){
        if(fading)return;
        Card c=route.next();
        if(setting(c.plate)==setting(now.card.plate))c=route.next();
        incoming=play(c);
        phase=0;fading=true;
    }
    void finish(){
        if(now.card.story==Story::Elves){
            if(now.clock>=elfFarewell-1e-6){elfBookmark=0;++elfPlot;}else elfBookmark=now.clock;
        }
        now=incoming;now.holdAge=0;fading=false;phase=0;++visit;dispatchCalls();
    }
    void cut(){if(!fading)cue();finish();}
    void dispatchCalls(){
        if(fading||hold()-now.holdAge<1.5)return;
        const auto c=now.card;
        if(c.story==Story::Bears)bearPending=false;
        if(c.story==Story::Yeti)yetiPending=false;
        bool woodland=c.plate==2||c.plate==4||c.plate==26||c.plate==29;
        auto cast=visits({c.story,c.plate,0,c.seed,{}}).cast;
        if(cast==Guest::Cutter||cast==Guest::Sled)return;
        if(bearPending&&c.story!=Story::Nativity&&(woodland||c.plate==23)&&
           cast!=Guest::Nativity){
            if(now.bearStart<0||now.clock-now.bearStart>=trailSeconds)now.bearStart=now.clock;
            bearPending=false;
        }
        if(yetiPending&&woodland){
            bool decorated=c.plate==4||(c.plate==29&&c.story!=Story::Snowballs);
            if(c.story!=Story::Yeti&&(now.yetiStart<0||(!decorated&&now.clock-now.yetiStart>=trailSeconds)))now.yetiStart=now.clock;
            yetiPending=false;
        }
    }
    void call(Story kind){
        (kind==Story::Bears?bearPending:yetiPending)=true;dispatchCalls();
    }
    void tick(double delta){
        weather+=delta;
        while(delta>0){
            if(!fading&&now.holdAge>=hold())cue();
            double step=std::min(delta,fading?fadeSeconds-phase:hold()-now.holdAge);
            now.clock+=step;now.holdAge+=step;delta-=step;
            if(fading){incoming.clock+=step;phase+=step;if(phase>=fadeSeconds-1e-9)finish();}
            else if(now.holdAge>=hold()-1e-9)cue();
        }
    }
};
}
