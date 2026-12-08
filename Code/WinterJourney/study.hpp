#pragma once
#include "journey.hpp"
#include <set>

namespace winter {
#include "trail_study.hpp"
inline void checkShow(const std::filesystem::path& dir){
    namespace fs=std::filesystem;fs::create_directories(dir);std::ofstream log(dir/L"validation.txt");
    if(!log)throw std::runtime_error("Cannot open validation log");
    auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
    JourneyClock sim(2033);std::set<uint32_t> seeds;std::set<Story> kinds;std::set<int> sets;int prior=-1;
    for(double t=0;t<4*60*60;t+=.125){
        if(!sim.fading&&!seeds.count(sim.now.card.seed)){check(setting(sim.now.card.plate)!=prior,"Back-to-back location");prior=setting(sim.now.card.plate);
            kinds.insert(sim.now.card.story);sets.insert(sim.now.card.plate);seeds.insert(sim.now.card.seed);}
        sim.tick(.125);
    }
    check(seeds.size()>115&&kinds.size()==23&&sets.size()==30,"Unbalanced four-hour route");
    log<<"Four-hour accelerated route: "<<seeds.size()<<" unique chapter seeds, "<<kinds.size()<<" activity classes, "<<sets.size()<<" plates.\n";
    checkVisitors(log);
    JourneyClock c(524);c.settingSeconds=10;c.tick(9.99);check(!c.fading,"Hold shortened");c.tick(.02);check(c.fading,"Missed automatic fade");
    JourneyClock yard(54);yard.now=yard.play({Story::Village,31,43});yard.tick(69.95);
    check(!yard.fading,"Automatic timing cut the courtyard game short");
    auto next=c.incoming.card.seed;c.tick(1.3);double at=c.phase;c.settingSeconds=90;check(c.phase==at,"Retiming interrupted transition");
    c.cue();check(next==c.incoming.card.seed,"Repeated cue restarted fade");c.cut();check(c.now.card.seed==next&&!c.fading,"Failed cut");
    c.now={{Story::Quiet,29,43},12,8};c.call(Story::Yeti);c.call(Story::Bears);
    check(!c.fading&&c.now.bearStart==12&&c.now.yetiStart==12&&c.now.holdAge==8,"Trail call advanced the show or lost a visitor");
    c.cue();c.call(Story::Yeti);c.incoming={{Story::Quiet,19,8},0,0};c.cut();
    check(c.yetiPending&&c.now.yetiStart<0,"Yeti appeared in the desert");c.cue();c.incoming={{Story::Quiet,4,16},0,0};c.cut();
    check(!c.yetiPending&&c.now.yetiStart==0,"Deferred trail visitor never arrived");
    JourneyClock book(17);auto first=book.play({Story::Elves,22,45});book.now=first;book.now.clock=77.8;book.cut();
    auto resumed=book.play({Story::Elves,22,399});check(resumed.card.seed==first.card.seed&&resumed.clock==77.8,"Orchard plot/ornaments did not resume");
    for(int hold:{-1,0,10,90}){
        JourneyClock finale(7);finale.settingSeconds=hold;finale.now=finale.play({Story::Elves,22,19});
        finale.tick(JourneyClock::elfFarewell-.05);check(!finale.fading,"Left Glacier before thirty seconds of finished lights");
        finale.tick(.10);check(finale.fading&&std::abs(finale.phase-.05)<.00001,"Missed Glacier farewell");
    }
    book.now=resumed;book.now.clock=JourneyClock::elfFarewell+1.;book.cut();auto fresh=book.play({Story::Elves,22,933});check(fresh.card.seed!=first.card.seed&&fresh.clock==0,"Finished orchard did not renew");
    Journey game(nullptr,1280,600);game.init(2033);game.backgroundLife=false;
    log<<"GPU: "<<fs::path(game.gpu).u8string()<<", "<<game.samples<<"x geometry MSAA\n"<<std::flush;
    for(int i:sets)check(bool(game.plates.at(i).color),"Automatic route references a missing photo");
    game.backgroundLife=true;
    for(int plate:{4,2,26,29}){
        Story host=plate==4?Story::Nativity:Story::Quiet;unsigned seed=0;
        if(plate!=4){
            while(seed<4096&&visits({host,plate,0,seed,lensFor(plate)}).cast!=Guest::Nativity)++seed;
            check(seed<4096,"Missing Nativity cameo");
        }
        Playing p{{host,plate,seed},arrivalStart(seed)+15.};
        p.bearStart=0;game.postcard(p,128);
        bool crib=false,lamb=false;
        for(const auto& d:game.actorsHere){
            crib|=d.group==Group::Cast&&d.model==11;lamb|=d.group==Group::Cast&&d.model==13;
            check(d.group!=Group::Wildlife||(d.model!=fauna::Hind&&d.model!=fauna::Calf&&d.model!=fauna::Harnessed&&
                  d.model!=fauna::Sow&&d.model!=fauna::Cub),"Reindeer or bear in a rendered manger scene");
        }
        check(crib&&lamb,"Wildlife exclusion inadvertently removed the Nativity");
    }
    game.backgroundLife=false;
    log<<"Primary manger and three rendered guest mangers: crib and lamb present; no reindeer or bears, including a forced bear request.\n";
    {
        std::vector<unsigned char> feet(1280*600);size_t planted=0;
        for(unsigned seed:{4u,23u,43u})for(int frame=0;frame<120*20;frame++){
            Scene pond{Story::Pond,30,frame/20.,seed,lensFor(30)};std::vector<Draw> paths;town::pond(pond,paths);
            for(const auto& d:paths)if(d.group==Group::Cast&&d.model<=1)for(V local:d.pose.soles){
                V sole=d.pose.world+ry(d.pose.yaw)(local*d.scale);
                if(std::abs(sole.y-.034f)>.005f)continue;
                auto projected=pond.cam.project(sole);int x=int(projected.x),y=int(projected.y);
                check(x>=0&&x<1280&&y>=0&&y<600,"Pond contact outside study frame");
                feet[y*1280+x]=255;++planted;
            }
        }
        check(planted>9000,"No meaningful pond contact sample");
        std::ofstream f(dir/"pond-soles.pgm",std::ios::binary);f<<"P5\n1280 600\n255\n";
        f.write(reinterpret_cast<const char*>(feet.data()),feet.size());if(!f)throw std::runtime_error("Write pond contact mask");
        log<<"Pond: "<<planted<<" planted blade samples across three seeds.\n";
    }
    struct Demo{Story story;int photo;double t;unsigned seed=43;};std::vector<Demo> demos{
        {Story::Bears,23,19.09},{Story::Deer,4,13},{Story::Snowballs,29,2.71},{Story::Yeti,29,12},
        {Story::Santa,11,4.97},{Story::Sleigh,5,23.1},{Story::Express,24,1.7},{Story::Market,25,19.46},
        {Story::Wreath,28,8.96},{Story::Cutter,26,.48},{Story::Sled,26,12},{Story::Nativity,4,6},
        {Story::Snowman,4,4.3},{Story::Owl,14,12},{Story::Lantern,11,13},{Story::Peek,21,4.7},
        {Story::Gifts,11,7.8},{Story::Rink,13,15},{Story::Elves,22,128.2},{Story::Quiet,19,15},{Story::Pond,30,8.3},{Story::Village,31,12.85},{Story::ShoreSkate,20,12.}};
    for(auto s:demos){
        Playing p{{s.story,s.photo,s.story==Story::Bears?23u:43u},s.t,0};
        game.postcard(p,128);game.ctx->CopyResource(game.final.tex.Get(),game.atmospheric.tex.Get());
        game.bmp(dir/("scene-"+std::to_string(int(s.story))+".bmp"));
        if(s.story!=Story::Quiet&&s.story!=Story::Elves&&s.story!=Story::Rink){
            auto n=game.actorsHere.size();check(n>0,"Missing actor dispatch for sample activity");
            if(s.story==Story::Nativity){
                for(unsigned id=22;id<=27;id++)check(std::count_if(game.actorsHere.begin(),game.actorsHere.end(),[&](const Draw& d){return d.group==Group::Cast&&d.model==id;})==1,"Missing Magus or offering");
            }else if(s.story==Story::Gifts){
                auto before=game.actorsHere;auto later=p;later.clock+=2.4;
                game.collection({s.story,s.photo,later.clock,43,lensFor(s.photo)});
                for(int j=0;j<6;j++)if(before[j].model!=10)check(len(before[j].pose.world-game.actorsHere[j].pose.world)>.016f,"Background shopper not walking");
            }
            log<<title(s.story)<<": "<<n<<" scene objects at t="<<s.t<<"\n";
            p.card.story=Story::Quiet;game.postcard(p,128);game.ctx->CopyResource(game.final.tex.Get(),game.atmospheric.tex.Get());
            game.bmp(dir/("plain-"+std::to_string(int(s.story))+".bmp"));
        }
    }
    for(unsigned seed=0;seed<12;seed++){
        Playing visit{{Story::Elves,22,seed},workshop::showTime(177),0};game.postcard(visit,20);
        check(game.actorsHere.size()==2,"Workshop omitted the Yeti or its crown");
        int stars=0;for(auto& d:game.actorsHere)if(d.group==Group::Wildlife&&d.model==fauna::CrownStar){
            ++stars;check(len(d.pose.world-fauna::crownSocket)<.0001f,"The star did not remain seated");}
        check(stars==1&&workshop::elfJobs==14,"Duplicate crown placement");
    }
    Playing star{{Story::Elves,22,19},workshop::showTime(176.64f),0};game.postcard(star,128);
    game.ctx->CopyResource(game.final.tex.Get(),game.atmospheric.tex.Get());game.bmp(dir/"yeti-crown.bmp");
    star.clock=workshop::showTime(189);game.postcard(star,128);check(game.actorsHere.size()==1,"Duplicate visitor remained at the finished tree");
    for(auto slot:{14,17,2,22,6,8,9,15}){
        Playing night{{Story::Quiet,slot,43},9,0};game.postcard(night,128);
        game.ctx->CopyResource(game.final.tex.Get(),game.atmospheric.tex.Get());game.bmp(dir/("northern-"+std::to_string(slot)+".bmp"));
    }
    {
        Playing clearing{{Story::Quiet,2,43},9,0};game.postcard(clearing,128);
        game.ctx->CopyResource(game.outgoing.tex.Get(),game.final.tex.Get());
        auto& plate=game.plates.at(2);
        for(int on:{0,1}){
            game.studio.weather[1]=0;game.studio.weather[2]=float(on);game.studio.weather[3]=-1;game.lights();
            game.bindTarget(game.atmospheric,game.w,game.h);
            ID3D11ShaderResourceView* layers[]={game.outgoing.srv.Get(),plate.mask.Get(),plate.emit.Get(),plate.color.Get(),game.people.srv.Get()};
            game.ctx->PSSetShaderResources(0,5,layers);game.quad(game.skyPS.Get());game.ctx->OMSetRenderTargets(0,nullptr,nullptr);
            ID3D11ShaderResourceView* none[5]{};game.ctx->PSSetShaderResources(0,5,none);
            game.ctx->CopyResource(game.final.tex.Get(),game.atmospheric.tex.Get());game.bmp(dir/("sky-holdout-"+std::to_string(on)+".bmp"));
        }
    }
    // Compare real receiver-depth pixels, not just whether the root of a tree
    // was closer than the root of an animal. The family must remain visible
    // through gaps around the very same foreground geometry.
    for(auto kind:{Story::Deer,Story::Bears}){
        int plate=kind==Story::Bears?29:4;
        auto saveLayer=[&](const std::string& label){
            game.bindTarget(game.scene,1280,600);game.ctx->PSSetShaderResources(2,1,game.plates[plate].color.GetAddressOf());
            game.drawList(0);game.ctx->OMSetRenderTargets(0,nullptr,nullptr);
            if(game.samples>1)game.ctx->ResolveSubresource(game.final.tex.Get(),0,game.scene.tex.Get(),0,DXGI_FORMAT_R8G8B8A8_UNORM_SRGB);
            else game.ctx->CopyResource(game.final.tex.Get(),game.scene.tex.Get());
            game.bmp(dir/("trees-"+std::to_string(plate)+"-"+label+".bmp"));
        };
        double best=plate==29?2.03:4.;
        Playing p{{kind,plate,23},best,0};game.postcard(p,128);
        saveLayer("combined");game.drawTrees=false;saveLayer("animals");game.drawTrees=true;game.actorsHere.clear();saveLayer("fir");
        log<<"Woodland "<<plate<<" overlap study t="<<best<<"\n";
    }
    float peak=-1;unsigned nightSeed=0;double when=0;
    for(unsigned seed=0;seed<8;seed++)for(int t=5;t<175;t+=8){
        Scene s{Story::Elves,22,double(t),seed,lensFor(22)};game.sceneLighting(s,83+t);
        if(game.studio.weather[2]>peak){peak=game.studio.weather[2];nightSeed=seed;when=t;}
    }
    check(peak>.74,"Missing auroral episodes over the Glacier tree");
    game.postcard({{Story::Elves,22,nightSeed},when,0},83+when);
    game.ctx->CopyResource(game.final.tex.Get(),game.atmospheric.tex.Get());game.bmp(dir/"glacier-ribbons.bmp");
    // Capture the revised night Nativity in motion and both correctly scaled
    // background snowball hosts; the rest of the route remains untouched.
    for(auto demo:std::array<Demo,4>{{{Story::Nativity,4,1.2},{Story::Nativity,4,13.7},{Story::Cutter,26,12.98},{Story::Snowman,4,4.56}}}){
        unsigned seed=demo.story==Story::Cutter?7u:4u;
        game.postcard({{demo.story,demo.photo,seed},demo.t,0},128);
        game.ctx->CopyResource(game.final.tex.Get(),game.atmospheric.tex.Get());game.bmp(dir/("detail-"+std::to_string(demo.photo)+"-"+std::to_string(int(demo.t))+".bmp"));
    }
    // Freeze pose, water, snow and aurora; isolate the bulb contribution in
    // actual GPU pixels, not merely the existence of a nonempty source mask.
    for(int id=1;id<int(game.plates.size());id++){
        auto& plate=game.plates[id];if(!plate.color)continue;
        game.postcard({{Story::Quiet,id,43},3.,0},128);
        for(int k=0;k<3;k++){
            game.studio.weather[0]=float(k)*2.81f;game.studio.weather[1]=game.studio.weather[2]=0;game.studio.weather[3]=-1;game.studio.site[1]=-1;game.lights();
            game.bindTarget(game.atmospheric,game.w,game.h);
            ID3D11ShaderResourceView* guide[]={plate.color.Get(),plate.mask.Get(),plate.emit.Get(),plate.color.Get(),nullptr};
            game.ctx->PSSetShaderResources(0,5,guide);game.quad(game.skyPS.Get());game.ctx->OMSetRenderTargets(0,nullptr,nullptr);
            game.ctx->CopyResource(game.final.tex.Get(),game.atmospheric.tex.Get());game.bmp(dir/("lamps-"+std::to_string(id)+"-"+std::to_string(k)+".bmp"));
        }
    }
    Playing a{{Story::Snowballs,29,43},2.66,0},b{{Story::Rink,13,78},17.1,0};
    game.clock.now=a;game.clock.incoming=b;game.clock.fading=true;game.clock.weather=128;
    for(int k=0;k<=2;k++){game.clock.phase=k*JourneyClock::fadeSeconds*.5;game.renderClock();game.bmp(dir/("fade-"+std::to_string(k)+".bmp"));}
    for(int k=0;k<2;k++){game.clock.now=k?b:a;game.clock.fading=false;game.renderClock();game.bmp(dir/("reference-"+std::to_string(k)+".bmp"));}
    // Show the same live transition as the player, without a camera move,
    // black frame or artificial slowdown inside the performance.
    auto capture=[&](const Playing& p,const std::string& tag){game.postcard(p,128);game.ctx->CopyResource(game.final.tex.Get(),game.atmospheric.tex.Get());game.bmp(dir/(tag+".bmp"));};
    Route round(304);std::set<std::pair<Story,int>> cards;
    for(int k=0;k<41;k++){
        auto card=round.next();check(cards.emplace(card.story,card.plate).second,"Duplicate card in full rendered round");
        auto it=std::find_if(demos.begin(),demos.end(),[&](Demo d){return d.story==card.story;});
        check(it!=demos.end(),"No camera cue for postcard");
        double t=card.story==Story::Quiet?7.8:it->t;
        capture({card,t,0},"round-"+std::to_string(k)+"-"+std::to_string(int(card.story))+"-"+std::to_string(card.plate));
    }
    for(auto card:std::array<Card,2>{{{Story::Village,31,43},{Story::Sled,26,43}}}){
        unsigned seed=0;
        while(seed<4096){auto v=visits({card.story,card.plate,0,seed,lensFor(card.plate)});
            if(v.fire.z>0&&(card.plate==31||v.owl))break;++seed;}
        check(seed<4096,"Missing eligible hill/yard fire or owl");card.seed=seed;
        for(double t:{1.,arrivalStart(seed)+8.,24.,43.}){
            std::string name=std::to_string(card.plate)+"-"+std::to_string(int(t*10));
            game.backgroundLife=false;capture({card,t,0},"winter-off-"+name);
            game.backgroundLife=true;capture({card,t,0},"winter-on-"+name);
        }
    }
    game.backgroundLife=false;
    for(int k=0;k<4;k++){
        capture({{Story::Yeti,29,43},std::array<double,4>{4.5,10.7,24.8,46.}[k],0},"meadow-star-"+std::to_string(k));
        int stars=0;for(auto& d:game.actorsHere)stars+=d.group==Group::Wildlife&&d.model==fauna::CrownStar;
        check(stars==2,"Missing meadow stars");
        capture({{Story::ShoreSkate,20,unsigned(k)},8.+3*k,0},"shore-ice-"+std::to_string(k));
        capture({{Story::Quiet,20,unsigned(k)},8.+3*k,0},"shore-water-"+std::to_string(k));
    }
    for(int k=0;k<4;k++)capture({{Story::Express,24,43},3.+10*k,0},"depot-work-"+std::to_string(k));
    for(int k=0;k<5;k++)capture({{Story::Village,31,43},std::array<double,5>{5.2,12.4,44.5,57.4,61.1}[k],0},"yard-story-"+std::to_string(k));
    capture({{Story::Elves,22,7},JourneyClock::elfStarSeated+9.,0},"full-dress-tree");
    unsigned fireSeed=0;while(visits({Story::Elves,22,0,fireSeed,lensFor(22)}).fire.z<=0)++fireSeed;
    for(int k=0;k<2;k++){
        Playing p{{Story::Elves,22,fireSeed},20.+.43*k,0};
        game.backgroundLife=false;capture(p,"glacier-no-hearth-"+std::to_string(k));
        game.backgroundLife=true;capture(p,"glacier-hearth-"+std::to_string(k));
    }
    double forestStart=arrivalStart(43);
    for(int k=0;k<3;k++){
        Playing p{{Story::Deer,4,43},forestStart+std::array<double,3>{10.7,24.8,44.}[k],0};
        capture(p,"cathedral-stars-"+std::to_string(k));
        int stars=0;for(auto& obj:game.actorsHere)stars+=obj.group==Group::Wildlife&&obj.model==fauna::CrownStar;
        check(stars==2,"Yeti lost a star during or after the two-tree visit");
        if(k==2)for(auto& obj:game.actorsHere)check(obj.group!=Group::Wildlife||obj.model!=fauna::Walker,"Yeti did not leave the decorated trees");
    }
    capture({{Story::Quiet,3,10},2.66,0},"lodge-snowballs");
    game.backgroundLife=false;
    for(int moment:{0,7,14}){
        Playing p{{Story::Snowman,4,4},double(moment),0};capture(p,"smile-"+std::to_string(moment));
        auto it=std::find_if(game.actorsHere.begin(),game.actorsHere.end(),[](auto& d){return d.group==Group::Cast&&d.model==14;});
        check(it!=game.actorsHere.end(),"No snowman");auto model=*it;game.actorsHere={model};
        for(int on:{1,0}){
            if(!on)for(int j=4;j<=10;j++)game.actorsHere[0].pose.bones[j].offset.y-=30;
            game.bindTarget(game.scene,game.w,game.h);game.ctx->PSSetShaderResources(2,1,game.plates[4].color.GetAddressOf());game.drawList(0);
            game.ctx->OMSetRenderTargets(0,nullptr,nullptr);
            if(game.samples>1)game.ctx->ResolveSubresource(game.final.tex.Get(),0,game.scene.tex.Get(),0,DXGI_FORMAT_R8G8B8A8_UNORM_SRGB);
            else game.ctx->CopyResource(game.final.tex.Get(),game.scene.tex.Get());
            game.bmp(dir/("mouth-"+std::to_string(moment)+"-"+std::to_string(on)+".bmp"));
        }
    }
    for(unsigned seed:{0u,2u}){
        for(double t:{0.,6.,13.4,20.2,24.,32.,41.,51.})
            capture({{Story::Market,25,seed},t,0},"buyers-"+std::to_string(seed)+"-"+std::to_string(int(t*10)));
    }
    for(int k=0;k<8;k++)capture({{Story::Elves,22,43},workshop::showTime(191)+k*.33,0},"festival-"+std::to_string(k));
    std::set<int> signs;
    for(unsigned seed=0;seed<4096&&signs.size()<12;seed++){
        int index=int(shuffleKey(seed^0xc39d5a17u)%12);
        if(!signs.insert(index).second)continue;
        Playing p{{Story::Quiet,21,seed},3.2,0};capture(p,"town-sign-"+std::to_string(index));
        check(int(game.studio.print[0])==index,"Wrong sign for this visit");
        p.clock=31.;game.postcard(p,218);check(int(game.studio.print[0])==index,"Town name changed mid-visit");
    }
    check(signs.size()==12,"Missing Driftless town sign");
    for(int k=0;k<49;k++)capture({{Story::Quiet,1,43},2.+k/24.,0},"yellowstone-"+std::to_string(k));
    for(int plate:{5,6,7,8,9,15,20})for(int k:{0,1})
        capture({{Story::Quiet,plate,43},2.+k/3.,0},"current-"+std::to_string(plate)+"-"+std::to_string(k));
    for(int shot:{0,1,2}){
        Scene s{Story::Express,24,.41+1.39*shot,43,lensFor(24)};
        game.postcard({{s.story,s.plate,s.seed},s.time,0},128);
        auto loco=std::find_if(game.actorsHere.begin(),game.actorsHere.end(),[](const Draw& d){return d.group==Group::Village&&d.model==village_art::Locomotive;});
        check(loco!=game.actorsHere.end(),"Cab study missing locomotive");
        V engine=loco->pose.world;auto cab=village_art::LocomotiveBind;
        auto engineer=std::find_if(game.actorsHere.begin(),game.actorsHere.end(),[&](const Draw& d){return d.group==Group::Village&&d.model==village_art::DriverActor&&std::abs(d.pose.world.x-engine.x-cab[4].x)<.01f;});
        check(engineer!=game.actorsHere.end(),"No driver for cab visibility check");
        auto save=[&](const std::string& tag){game.bindTarget(game.scene,game.w,game.h);
            game.ctx->PSSetShaderResources(2,1,game.plates[24].color.GetAddressOf());game.drawList(0);
            game.ctx->OMSetRenderTargets(0,nullptr,nullptr);
            if(game.samples>1)game.ctx->ResolveSubresource(game.final.tex.Get(),0,game.scene.tex.Get(),0,DXGI_FORMAT_R8G8B8A8_UNORM_SRGB);
            else game.ctx->CopyResource(game.final.tex.Get(),game.scene.tex.Get());
            game.bmp(dir/("cab-"+std::to_string(shot)+"-"+tag+".bmp"));};
        log<<"Cab study "<<shot<<" seat x/y "<<s.cam.project(engine+cab[4]).x<<" "<<s.cam.project(engine+cab[4]).y<<"\n";
        game.ctx->CopyResource(game.final.tex.Get(),game.atmospheric.tex.Get());game.bmp(dir/("railway-"+std::to_string(shot)+".bmp"));
        auto seated=*engineer;save("occupied");game.actorsHere.erase(engineer);save("empty");
        game.actorsHere={seated};save("driver");
    }
    auto example=[&](Story story,int plate,Guest cast,bool owl,bool fire){
        for(unsigned seed=0;seed<20000;++seed){
            Scene s{story,plate,0,seed,lensFor(plate)};auto v=visits(s);
            if(v.cast==cast&&v.owl==owl&&(v.fire.z>0)==fire)return seed;
        }throw std::runtime_error("No seed for scheduled background performance");
    };
    const auto pit=example(Story::Yeti,29,Guest::None,false,true);
    const auto elves=example(Story::Snowman,4,Guest::Elves,false,false);
    const auto crib=example(Story::Quiet,26,Guest::Nativity,false,false);
    const auto tow=example(Story::Snowballs,29,Guest::Sled,false,false);
    const auto coach=example(Story::Express,24,Guest::Cutter,false,false);
    const auto sky=example(Story::Quiet,12,Guest::None,true,false);
    unsigned roofSeed=0;while(!visits({Story::Quiet,21,0,roofSeed,lensFor(21)}).owl)++roofSeed;
    for(int k=0;k<=60;k++){
        Playing p{{Story::Quiet,21,roofSeed},k*fauna::townFlightSeconds/60.,0};
        game.backgroundLife=false;capture(p,"roof-clear-"+std::to_string(k));
        game.backgroundLife=true;capture(p,"roof-owl-"+std::to_string(k));
    }
    for(auto g:{Guest::Deer,Guest::Bears})for(int plate:{2,4,29}){
        Story host=plate==4?Story::Snowman:plate==29?Story::Snowballs:Story::Quiet;
        auto seed=example(host,plate,g,false,false);
        Playing p{{host,plate,seed},arrivalStart(seed)+15.,0};capture(p,"trail-"+std::to_string(plate)+"-"+std::to_string(int(g)));
    }
    for(auto p:std::array<Playing,10>{{{{Story::Yeti,29,pit},13},{{Story::Yeti,29,pit},13.47},
        {{Story::Snowman,4,elves},12},{{Story::Quiet,26,crib},9},{{Story::Snowballs,29,tow},24},
        {{Story::Express,24,coach},21},{{Story::Quiet,12,sky},arrivalStart(sky)+8.+((sky&1)?2.7:-2.7)},
        {{Story::Snowman,4,example(Story::Snowman,4,Guest::Yeti,false,false)},14},
        {{Story::Snowballs,29,example(Story::Snowballs,29,Guest::Bears,false,false)},16},
        {{Story::Cutter,26,example(Story::Cutter,26,Guest::Deer,false,false)},18}}}){
        auto tag=std::to_string(p.card.plate)+"-"+std::to_string(int(100*p.clock));
        game.backgroundLife=false;capture(p,"without-"+tag);
        game.backgroundLife=true;capture(p,"with-"+tag);
    }
    int owlCount=0;std::set<int> habitats[9];
    for(unsigned k=0;k<4096;k++){
        owlCount+=visits({Story::Quiet,12,0,k,lensFor(12)}).owl;
        for(auto host:std::array<Card,7>{{{Story::Quiet,2},{Story::Snowman,4},{Story::Cutter,26},{Story::Yeti,29},{Story::Express,24},{Story::Snowballs,29},{Story::Quiet,16}}}){
            auto v=visits({host.story,host.plate,0,k,lensFor(host.plate)});
            habitats[int(v.cast)].insert(host.plate);if(v.fire.z>0)habitats[8].insert(host.plate);
        }
    }
    for(int i=1;i<9;i++)check(habitats[i].size()>=2,"An incidental only has one host");
    check(owlCount>220&&owlCount<390,"Owl not infrequent");log<<"Owl: "<<owlCount<<" of 4096 eligible sky seeds; all seven ground roles and fire on multiple plates.\n";
    game.backgroundLife=false;
    for(int pos=0;pos<45;++pos){
        Playing p{{Story::Sleigh,5,43},double(pos),0};game.postcard(p,128);
        check(game.studio.lens[3]==0,"Mountain sky stencil still applied to Santa");
        auto tag=std::to_string(pos);
        game.ctx->CopyResource(game.final.tex.Get(),game.atmospheric.tex.Get());game.bmp(dir/("flight-"+tag+".bmp"));
        game.ctx->CopyResource(game.final.tex.Get(),game.people.tex.Get());game.bmp(dir/("team-"+tag+".bmp"));
        p.card.story=Story::Quiet;capture(p,"mountain-"+tag);
    }
    for(int moment:{1,6,8,10,14,16,22,43})capture({{Story::Gifts,11,43},double(moment),0},"parcel-"+std::to_string(moment));
    auto streetLayers=[&](const std::string& tag){
        for(bool mask:{false,true}){
            ID3D11ShaderResourceView* depth=mask?game.streetDepth.Get():nullptr;
            game.ctx->PSSetShaderResources(14,1,&depth);game.bindTarget(game.scene,game.w,game.h);
            game.ctx->PSSetShaderResources(2,1,game.plates[11].color.GetAddressOf());game.drawList(0);
            game.ctx->OMSetRenderTargets(0,nullptr,nullptr);
            if(game.samples>1)game.ctx->ResolveSubresource(game.final.tex.Get(),0,game.scene.tex.Get(),0,DXGI_FORMAT_R8G8B8A8_UNORM_SRGB);
            else game.ctx->CopyResource(game.final.tex.Get(),game.scene.tex.Get());
            game.bmp(dir/((mask?std::string("street-depth-"):std::string("street-plain-"))+tag+".bmp"));
        }
    };
    for(int k=0;k<=60;k++){
        game.postcard({{Story::Gifts,11,43},double(k),0},128);streetLayers(std::to_string(k));
    }
    for(int fixture:{0,1})for(int nearSide:{0,1}){
        float x=fixture?273.f:129.f,y=(fixture?511.f:528.f)+(nearSide?20.f:-18.f);
        auto passer=town::walker(6,lensFor(11),0,x,y,0,0,1.f,.08f,0);
        game.actorsHere.clear();passer.emit(game.actorsHere);streetLayers(std::to_string(fixture)+"-control-"+std::to_string(nearSide));
    }
    capture({{Story::Wreath,28,43},8.62,0},"wreath-hat");
    capture({{Story::Village,31,31},12.85,0},"claudia-lantern");
    for(int centis:{214,590,876})capture({{Story::Nativity,4,43},centis/100.,0},"lamb-"+std::to_string(centis));
    game.backgroundLife=true;
    const std::array<Demo,13> cuts{{
        {Story::Quiet,1,32.},{Story::Rink,13,67.534,52},{Story::Pond,30,20.61,80},{Story::ShoreSkate,20,4.204,62},
        {Story::Nativity,4,5.9},{Story::Market,25,10.5},{Story::Gifts,11,23.},{Story::Snowballs,29,3.266,2},
        {Story::Village,31,63.015,3},{Story::Wreath,28,17.25},{Story::Elves,22,workshop::visitStart(5)+2.5},{Story::Snowman,4,14.684,9},
        {Story::Elves,22,JourneyClock::elfStarSeated+9.}}};
    for(int n=0;n<36*int(cuts.size());n++){
        int k=n/36;int j=n%36;auto shot=cuts[k];
        auto shotSeed=[&](Demo d){return d.photo==22?fireSeed:d.photo==21?roofSeed:d.seed;};
        game.clock.now={{shot.story,shot.photo,shotSeed(shot)},shot.t-1.1+j/12.,0};
        game.clock.fading=j>=29&&k+1<int(cuts.size());
        if(game.clock.fading){
            auto nextShot=cuts[k+1];
            game.clock.incoming={{nextShot.story,nextShot.photo,shotSeed(nextShot)},nextShot.t-1.1-(36-j)/12.,0};
            game.clock.phase=JourneyClock::fadeSeconds*(j-28)/8.;
        }
        game.clock.weather=128+n/12.;game.renderClock();game.bmp(dir/("motion-"+std::to_string(n)+".bmp"));
    }
    log<<"Crossfade endpoints and midpoint, all activity stills, and "<<36*cuts.size()<<" preview frames captured.\n";
}
}
