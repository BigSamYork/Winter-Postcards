#pragma once
#include "route.hpp"
#include "visits.hpp"
#include "../GlacierElves/glacier.hpp"
#include "Cast/cast.hpp"
#include "Wildlife/wildlife.hpp"
#include "Wildlife/polar_wardrobe.hpp"
#include "Wildlife/photo_trees.hpp"
#include "NorthVillage/village31.hpp"
#include "NorthVillage/build_snowman.hpp"
#include "Village/village.hpp"
#include "Tracks/tracks.hpp"
#include "Tracks/yeti.hpp"
#include "Tracks/snowball.hpp"
#include "Depot/depot.hpp"
#include "SledHill/snow.hpp"
#include "Superior/shore.hpp"
#include "Superior/wardrobe.hpp"

namespace winter {
inline Camera lensFor(int plate){
    switch(plate){
    case 4:return {275,1020,2.20f};
    case 11:return {344,960,2.03f};
    case 23:return {243,1000,2.0f};
    case 24:return {211,900,3.80f};
    case 25:return {355,990,1.60f};
    case 26:return {235,960,2.27f};
    case 28:return {153,930,1.56f};
    case 29:return {245,1030,1.96f};
    case 30:return {194,920,2.26f};
    case 31:return village31::camera;
    default:return {190,1020,2.14f};}
}
struct Library{std::vector<Actor> models;std::vector<ComPtr<ID3D11ShaderResourceView>> maps;};
struct Plate{ComPtr<ID3D11ShaderResourceView> color,mask,emit;};
struct Pipeline{ComPtr<ID3D11VertexShader> vs;ComPtr<ID3D11PixelShader> ps,composite;};
struct Studio {float lens[4],light[4],weather[4],site[4],radiance[4],hearth[4],print[4];};
struct Journey:workshop::Glacier{
    std::array<Actor,3> parked;std::vector<ComPtr<ID3D11ShaderResourceView>> otherMaps;
    std::array<Pipeline,3> programs;bool treeCast=false;
    std::array<Library,3> libraries;std::array<Plate,64> plates;ComPtr<ID3D11Buffer> stage;
    ComPtr<ID3D11PixelShader> skyPS,blendPS;Studio studio{};
    ComPtr<ID3D11BlendState> alphaBlend;ComPtr<ID3D11DepthStencilState> depthRead;
    Library photoTreeLibrary;std::vector<PhotoTree> forest;bool drawTrees=true,backgroundLife=true;
    snow_tracks::Maps snow; snow_tracks::YetiBuffer yetiSnow;
    snow_tracks::SnowballBuffer kidSnow;
    sled_hill::SnowBuffer hillSnow;unsigned shoreScarf=0;
    ComPtr<ID3D11ShaderResourceView> shoreIce;
    ComPtr<ID3D11ShaderResourceView> sweater,hearth,townSign,riverField,streetDepth;
    ComPtr<ID3D11PixelShader> workshopDay;
    std::vector<const Draw*> translucent;
    Target atmospheric,outgoing;JourneyClock clock{0};double previous=-1;bool initialized=false;
    int savedHold=-1;std::vector<Draw> actorsHere;std::wstring cueLabel;double labelUntil=-1;
    static constexpr const wchar_t* pref=L"Software\\Christmas Lantern II";
    Journey(HWND win,int width,int height):Glacier(win,width,height){
        programs[0]={meshVS,meshPS,icePS};
        auto vs=[&](int id,auto& shader){Blob b(id);require(device->CreateVertexShader(b.data,b.size,nullptr,&shader),"Journey vertex shader");};
        auto ps=[&](int id,auto& shader){Blob b(id);require(device->CreatePixelShader(b.data,b.size,nullptr,&shader),"Journey pixel shader");};
        vs(112,programs[1].vs);ps(113,programs[1].ps);ps(115,programs[1].composite);
        vs(122,programs[2].vs);ps(123,programs[2].ps);ps(125,programs[2].composite);ps(126,skyPS);ps(127,blendPS);
        std::vector<Actor> elves;loadLibrary(111,true,elves,otherMaps);std::move(elves.begin(),elves.end(),parked.begin());
        loadLibrary(149,false,photoTreeLibrary.models,photoTreeLibrary.maps);
        Blob pit(150);hearth=texture(pit.data,UINT(pit.size),true,false);
        Blob lettering(152);townSign=texture(lettering.data,UINT(lettering.size),true,false);
        Blob river(153);riverField=texture(river.data,UINT(river.size),false,false);
        Blob street(154);streetDepth=texture(street.data,UINT(street.size),false,false);
        Blob ice(155);shoreIce=texture(ice.data,UINT(ice.size),true,false);
        ps(151,workshopDay);
        Blob snowData(147);snow.load(device.Get(),snowData.data,snowData.size);yetiSnow.create(device.Get());
        kidSnow.create(device.Get());
        hillSnow.create(device.Get());
        Blob knit(148);sweater=texture(knit.data,UINT(knit.size),true,false);
        for(int k=0;k<3;k++)loadLibrary(131+k,false,libraries[k].models,libraries[k].maps);
        depot::mount(device.Get(),libraries[1].models,libraries[1].maps);
        shoreScarf=superior::installScarves(*this,libraries[2]);
        Blob b(140);if(std::memcmp(b.take(8),"PLATES02",8))throw std::runtime_error("Invalid photographic library");
        UINT count=b.u32();for(UINT i=0;i<count;i++){
            unsigned id=b.u32();if(!id||id>=plates.size()||plates[id].color)throw std::runtime_error("Invalid photo plate id");
            UINT nc=b.u32();auto c=b.take(nc);plates[id].color=texture(c,nc,true,false);
            UINT nm=b.u32();auto m=b.take(nm);plates[id].mask=texture(m,nm,false,false);
            UINT ne=b.u32();auto e=b.take(ne);plates[id].emit=texture(e,ne,false,false);
        }
        if(b.size)throw std::runtime_error("Invalid trailing plate data");
        atmospheric=target(w,h,1,false,true);outgoing=target(w,h,1,false,true);
        D3D11_BUFFER_DESC cb{};cb.ByteWidth=sizeof(studio);cb.Usage=D3D11_USAGE_DYNAMIC;cb.BindFlags=D3D11_BIND_CONSTANT_BUFFER;cb.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        require(device->CreateBuffer(&cb,nullptr,&stage),"Journey lighting buffer");actorsHere.reserve(256);
        D3D11_DEPTH_STENCIL_DESC ds{};ds.DepthEnable=TRUE;ds.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;ds.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
        require(device->CreateDepthStencilState(&ds,&depthRead),"Particle depth policy");
        D3D11_BLEND_DESC bd{};auto& blend=bd.RenderTarget[0];blend.BlendEnable=TRUE;blend.SrcBlend=D3D11_BLEND_SRC_ALPHA;blend.DestBlend=D3D11_BLEND_INV_SRC_ALPHA;
        blend.BlendOp=blend.BlendOpAlpha=D3D11_BLEND_OP_ADD;blend.SrcBlendAlpha=D3D11_BLEND_ONE;blend.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;
        blend.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;require(device->CreateBlendState(&bd,&alphaBlend),"Soft smoke blending");
        DWORD value=0,bytes=sizeof(value);auto err=RegGetValueW(HKEY_CURRENT_USER,pref,L"SceneHold",RRF_RT_REG_DWORD,nullptr,&value,&bytes);
        if(err==ERROR_SUCCESS){
            if(value>90||value%10)throw std::runtime_error("Invalid saved scene hold in HKCU\\Software\\Christmas Lantern II");
            savedHold=int(value);
        }else if(err!=ERROR_FILE_NOT_FOUND&&err!=ERROR_PATH_NOT_FOUND)throw std::runtime_error("Unable to read saved scene hold");
    }
    void init(uint32_t seed){
        clock=JourneyClock(seed);clock.settingSeconds=savedHold;initialized=true;
    }
    bool control(WPARAM key,HWND win){
        if(!initialized)return false;
        if(key==VK_RIGHT||key==VK_SPACE){clock.cue();return true;}if(key=='N'||key==VK_NEXT){clock.cut();return true;}
        if(key=='Y'||key=='B'){
            auto& p=clock.now;
            Scene s{p.card.story,p.card.plate,p.clock,p.card.seed,lensFor(p.card.plate)};
            auto scheduled=visits(s).cast;float elapsed=arrivalClock(s);
            if(!clock.fading&&(key=='B'?p.bearStart:p.yetiStart)<0&&elapsed>=0&&(elapsed<trailSeconds||(key=='Y'&&(s.plate==4||(s.plate==29&&s.story!=Story::Snowballs))))&&
               scheduled==(key=='B'?Guest::Bears:Guest::Yeti)){
                cueLabel=key=='B'?L"Polar bears on the trail":L"Yeti on the trail";
                labelUntil=clock.weather+3;return true;
            }
            clock.call(key=='B'?Story::Bears:Story::Yeti);
            cueLabel=(key=='B'?clock.bearPending:clock.yetiPending)?L"Wildlife requested for the next snowy trail":
                     key=='B'?L"Polar bears on the trail":L"Yeti on the trail";
            labelUntil=clock.weather+3;return true;
        }
        if(key=='A'||(key>='0'&&key<='9')||(key>=VK_NUMPAD0&&key<=VK_NUMPAD9)){
            int val=key=='A'?-1:int(key>=VK_NUMPAD0?key-VK_NUMPAD0:key-'0')*10;
            if(val!=clock.settingSeconds){DWORD value=DWORD(val);
                LSTATUS err=val<0?RegDeleteKeyValueW(HKEY_CURRENT_USER,pref,L"SceneHold"):RegSetKeyValueW(HKEY_CURRENT_USER,pref,L"SceneHold",REG_DWORD,&value,sizeof(value));
                if(err!=ERROR_SUCCESS&&!(val<0&&(err==ERROR_PATH_NOT_FOUND||err==ERROR_FILE_NOT_FOUND))){
                    MessageBoxW(win,L"The new scene hold could not be saved. The setting was not changed.",L"Christmas Lantern II",MB_OK|MB_ICONERROR);return true;}
                clock.settingSeconds=val;
            }
            cueLabel=val<0?L"Scene hold: original timing":val==0?L"Scene hold: 60-120 seconds":L"Scene hold: "+std::to_wstring(val)+L" seconds";
            labelUntil=clock.weather+3;
            return true;
        }
        return false;
    }
    void lights(){
        D3D11_MAPPED_SUBRESOURCE m{};require(ctx->Map(stage.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&m),"Upload scene lighting");
        memcpy(m.pData,&studio,sizeof(studio));ctx->Unmap(stage.Get(),0);
        ctx->VSSetConstantBuffers(1,1,stage.GetAddressOf());ctx->PSSetConstantBuffers(1,1,stage.GetAddressOf());
    }
    void choose(int pipeline){
        if(pipeline!=2&&treeCast!=(pipeline==1)){actors.swap(parked);textures.swap(otherMaps);treeCast=!treeCast;}
        meshVS=programs[pipeline].vs;meshPS=programs[pipeline].ps;icePS=programs[pipeline].composite;
    }
    void sceneLighting(const Scene& s,double evening){
        bool warm=s.plate==11||s.plate==25||s.plate==4||s.plate==21||s.plate==28;
        bool sun=s.plate==22||s.plate==16||s.plate==23||s.plate==24||s.plate==26||s.plate==27;
        auto& p=studio;p.lens[0]=s.cam.focal;p.lens[1]=s.cam.horizon;p.lens[2]=s.cam.eye;
        p.print[0]=float(shuffleKey(s.seed^0xc39d5a17u)%12);
        p.print[1]=float(s.story==Story::ShoreSkate);
        p.lens[3]=float(s.story==Story::Peek);
        auto site=backgroundLife?visits(s).fire:V{};
        p.hearth[0]=site.x;p.hearth[1]=site.y;p.hearth[2]=site.z;p.hearth[3]=float(s.seed%223)*.083f;
        V dir=unit(s.plate==23?V{.84f,.46f,-.55f}:warm?V{-.58f,.78f,.26f}:sun?V{-.72f,.54f,.48f}:V{-.62f,.68f,.53f});
        p.light[0]=dir.x;p.light[1]=dir.y;p.light[2]=dir.z;p.light[3]=warm?1.25f:sun?1.10f:.94f;
        p.radiance[0]=warm?1.28f:1.04f;p.radiance[1]=warm?.83f:sun?.93f:.99f;p.radiance[2]=warm?.55f:sun?.79f:1.16f;p.radiance[3]=warm?.78f:.93f;
        p.site[0]=float(s.plate);p.site[1]=float(std::fmod(s.time,12000.));p.site[2]=float(s.seed%991)*.071f;
        p.site[3]=s.story==Story::Cutter?1.f:s.story==Story::Sled?2.f:0.f;
        // One persistent weather clock, with a location-specific climate.
        double position=evening/72.;int64_t slot=int64_t(std::floor(position));float f=ease(float(position-slot));
        auto density=[&](int64_t k){constexpr float values[]={0,.13f,.33f,.61f,.95f,.43f};return values[shuffleKey(uint32_t(k)+clock.key)%6];};
        float climate=(s.plate==18||s.plate==19||(s.plate>=5&&s.plate<=9)||s.plate==15)?0.f:(s.plate==22||s.plate==16)?.32f:1.f;
        p.weather[0]=float(evening);p.weather[1]=mix(density(slot),density(slot+1),f)*climate;
        p.weather[2]=(s.plate==19||s.plate==2||s.plate==14||s.plate==17)? .77f+.22f*std::sin(float(evening*.081)):0;
        if(s.plate==22){
            auto episode=int(std::floor(s.time/46.));float t=float(s.time-46.*episode);
            uint32_t sky=shuffleKey(s.seed^uint32_t(episode)*0x987b5a13u);
            float start=float((sky>>6)%9),duration=21.f+float((sky>>16)%10);
            float gate=ease((t-start)/4.4f)*(1-ease((t-start-duration)/4.8f));
            p.weather[2]=(sky%5==0?0.f:gate)*(.67f+.23f*std::sin(float(evening)*.37f)+.10f*std::sin(float(evening)*1.58f));
            p.light[3]=.43f;p.radiance[0]=.73f;p.radiance[1]=.83f;p.radiance[2]=1.15f;p.radiance[3]=.51f;
        }
        bool night=s.plate==5||s.plate==17||s.plate==19||s.plate==14||s.plate==21;
        p.weather[3]=night&&s.seed%3==0?float((s.time-(9.+s.seed%8))/.96):-1.f;
        lights();
    }
    void collection(const Scene& s){
        actorsHere.clear();wildlife(s,actorsHere);village(s,actorsHere);town::perform(s,actorsHere);
        depot::perform(s,actorsHere);sled_hill::perform(s,actorsHere);
        if(s.story==Story::ShoreSkate)superior::perform(s,actorsHere,shoreScarf);
        town::backgroundSnowballs(s,actorsHere);
        if(s.story==Story::Pond)town::pond(s,actorsHere);
        if(s.story==Story::Village){village31::perform(s,actorsHere);snowyard::perform(s,actorsHere);}
        town::dressClaudia(s.seed,actorsHere);
    }
    void extras(const Scene& s,Visits v){
        Scene g=s;float t=arrivalClock(s);
        float skyTime=s.plate==21?float(s.time):t;
        if(v.owl&&skyTime>=0&&skyTime<(s.plate==21?fauna::townFlightSeconds:16.f)){
            g.story=Story::Owl;g.time=skyTime;g.crossing=true;wildlife(g,actorsHere);g.crossing=false;
        }
        size_t first=actorsHere.size();
        if(isAnimal(v.cast))return; // uses the same local clock and footprint path as keyboard calls
        if(v.cast==Guest::Sled||v.cast==Guest::Cutter){
            g.story=v.cast==Guest::Sled?Story::Sled:Story::Cutter;g.time=t;backgroundTransport(g,actorsHere);return;
        }
        if(v.cast!=Guest::Elves&&v.cast!=Guest::Nativity)return;
        V mark=stageMark(s.plate,v.cast),dest=s.cam.ground(mark.x,mark.y),origin{};
        if(v.cast==Guest::Elves){
            auto& models=treeCast?actors:parked;
            float workTime=std::min(workshop::showTime(161.f),float(s.time)+float(s.seed%15));
            std::array<workshop::Elf,2> crew;auto poses=workshop::poses({models[0].bind,models[1].bind},workTime,crew);
            poses[2].bones[16].offset.y=-30;origin=workshop::tree;
            for(unsigned i=0;i<3;i++){Draw d;d.group=Group::Workshop;d.model=i;d.pose=poses[i];actorsHere.push_back(d);}
            params.viewport[0]=workTime;params.viewport[1]=float(s.seed%4);params.viewport[3]=0;
        }else{
            g.story=Story::Nativity;g.cam=lensFor(4);g.time=s.time;origin=g.cam.ground(879,542);town::nativity(g,actorsHere);
        }
        moveStage(actorsHere,first,origin,dest,mark.z);
    }
    void drawOne(const Draw& d,int mode){
        if(d.group==Group::Workshop){
            ctx->PSSetShader(workshopDay.Get(),nullptr,0);
            figure((treeCast?actors:parked).at(d.model),treeCast?textures:otherMaps,d.pose,int(d.model),mode,d.scale);
            ctx->PSSetShader(meshPS.Get(),nullptr,0);return;
        }
        params.viewport[2]=float(d.group==Group::Wildlife&&d.model==fauna::Snowy&&studio.site[0]!=26.f);
        auto& lib=libraries.at(int(d.group));figure(lib.models.at(fauna::wardrobeModel(d,actorsHere)),lib.maps,d.pose,int(d.model),mode,d.scale,sat(d.opacity),d.member);
        params.viewport[2]=0;
    }
    void drawList(int mode){
        figurePass(mode);translucent.clear();
        if(drawTrees)for(auto& t:forest)figure(photoTreeLibrary.models.at(t.model),photoTreeLibrary.maps,t.pose,int(t.model),mode,t.scale);
        for(auto& d:actorsHere){
            if(d.opacity<=0||(mode==2&&!d.shadow))continue;
            if(mode!=2&&d.opacity<.997f){translucent.push_back(&d);continue;}
            drawOne(d,mode);
        }
        if(!translucent.empty()){
            std::stable_sort(translucent.begin(),translucent.end(),[](auto a,auto b){return a->pose.world.z<b->pose.world.z;});
            ctx->OMSetBlendState(alphaBlend.Get(),nullptr,0xffffffffu);ctx->OMSetDepthStencilState(depthRead.Get(),0);
            for(auto d:translucent)drawOne(*d,mode);
            ctx->OMSetBlendState(nullptr,nullptr,0xffffffffu);ctx->OMSetDepthStencilState(depthOn.Get(),0);
        }
    }
    void postcard(const Playing& playing,double evening){
        const auto& c=playing.card;
        Scene s{c.story,c.plate,playing.clock,c.seed,lensFor(c.plate)};
        if(c.story==Story::ShoreSkate)s.cam=superior::camera;
        s.meadowCourt=c.plate==29&&c.story==Story::Snowballs;
        actingTime=s.time;actingSeed=s.seed;
        auto& plate=plates.at(c.plate);if(!plate.color)throw std::runtime_error("Missing photographic setting "+std::to_string(c.plate));
        sceneLighting(s,evening);
        snow.bind(ctx.Get());kidSnow.bind(ctx.Get(),s);hillSnow.bind(ctx.Get(),s);forest.clear();
        auto v=backgroundLife?visits(s):Visits{};double start=arrivalStart(s.seed);
        double bear=playing.bearStart,yeti=playing.yetiStart;
        if(yeti<0&&v.cast==Guest::Yeti)yeti=start;
        if(bear<0&&v.cast==Guest::Bears)bear=start;
        if(s.story==Story::Nativity||v.cast==Guest::Nativity)bear=-1;
        Scene footprint=s;
        if(s.story==Story::Elves)footprint.time=workshop::blockingTime(float(s.time));
        if(yeti>=0&&s.story!=Story::Yeti){footprint.story=Story::Yeti;footprint.time=std::max(0.,s.time-yeti);footprint.crossing=true;}
        yetiSnow.bind(ctx.Get(),footprint,s.story==Story::Elves,footprint.crossing?trailSeconds:1e10);
        if(c.story==Story::Rink){choose(0);ctx->PSSetShaderResources(9,1,sweater.GetAddressOf());Renderer::frame(s.time,s.seed);}
        else if(c.story==Story::Elves){
            ctx->PSSetShaderResources(10,1,hearth.GetAddressOf());
            choose(1);actorsHere.clear();yetiTopper(footprint,actorsHere);
            // Sometimes a single owl crosses the open sky during the light show.
            double owlTime=s.time-(workshop::showTime(187.f)+shuffleKey(c.seed^771u)%4);
            if(backgroundLife&&shuffleKey(c.seed^311u)%3==0&&owlTime>=0&&owlTime<16){
                Scene owl{Story::Owl,22,owlTime,s.seed,s.cam,true};fauna::bird(owl,actorsHere);
                ctx->PSSetShaderResources(11,1,plate.mask.GetAddressOf());
            }
            Glacier::frameWithGuests(std::min(double(workshop::cycle)-2.03,s.time),c.seed,14,[&](int mode){
                if(actorsHere.empty())return;
                choose(2);drawList(mode);choose(1);
            },plate.color.Get(),s.time);
        }
        else{
            choose(2);collection(s);extras(s,v);
            ctx->PSSetShaderResources(11,1,plate.mask.GetAddressOf());
            if(s.plate==11||s.plate==25)ctx->PSSetShaderResources(14,1,streetDepth.GetAddressOf());
            auto localCall=[&](Story type,double from){
                if(from<0||s.time-from>=trailSeconds||s.time<from||s.story==type)return;
                Scene guest=s;guest.story=type;guest.time=s.time-from;guest.crossing=true;
                wildlife(guest,actorsHere);
            };
            localCall(Story::Bears,bear);localCall(Story::Yeti,yeti);
            if(s.story==Story::Yeti)forestStars(s,actorsHere);
            else if((s.plate==4||s.plate==29)&&yeti>=0&&s.time>=yeti){
                Scene decorator=s;decorator.story=Story::Yeti;decorator.crossing=true;decorator.time=s.time-yeti;
                forestStars(decorator,actorsHere);
            }
            if(v.cast==Guest::Deer)localCall(Story::Deer,start);
            unsigned members[4][256]{};
            for(auto& d:actorsHere)d.member=members[int(d.group)][d.model]++;
            // Dress the set on entry, including manually callable woods: summoning a bear must not summon a tree.
            photoTrees(s,s.plate==2||s.plate==4||s.plate==29,false,forest);
            bool reflective=c.story==Story::Bears||c.story==Story::Deer||c.story==Story::Pond||c.story==Story::ShoreSkate;
            bindTarget(reflection,w/2,h/2);if(reflective){ctx->PSSetShaderResources(2,1,plate.color.GetAddressOf());drawList(1);}
            bindTarget(shade,w/2,h/2);drawList(2);
            bindTarget(scene,w,h);ctx->PSSetShaderResources(2,1,plate.color.GetAddressOf());drawList(0);
            ctx->OMSetRenderTargets(0,nullptr,nullptr);
            if(samples>1)ctx->ResolveSubresource(people.tex.Get(),0,scene.tex.Get(),0,DXGI_FORMAT_R8G8B8A8_UNORM_SRGB);
            else ctx->CopyResource(people.tex.Get(),scene.tex.Get());
            bindTarget(final,w,h);ID3D11ShaderResourceView* layers[]={plate.color.Get(),plate.mask.Get(),reflection.srv.Get(),shade.srv.Get(),people.srv.Get()};
            ctx->PSSetShaderResources(10,1,hearth.GetAddressOf());
            if(s.plate==21)ctx->PSSetShaderResources(13,1,townSign.GetAddressOf());
            if((s.plate>=6&&s.plate<=9)||s.plate==15||s.plate==20)ctx->PSSetShaderResources(12,1,riverField.GetAddressOf());
            if(c.story==Story::ShoreSkate)ctx->PSSetShaderResources(15,1,shoreIce.GetAddressOf());
            ctx->PSSetShaderResources(0,5,layers);quad(icePS.Get());ctx->OMSetRenderTargets(0,nullptr,nullptr);
        }
        bindTarget(atmospheric,w,h);ID3D11ShaderResourceView* layers[]={final.srv.Get(),plate.mask.Get(),plate.emit.Get(),plate.color.Get(),people.srv.Get()};
        ctx->PSSetShaderResources(0,5,layers);quad(skyPS.Get());ctx->OMSetRenderTargets(0,nullptr,nullptr);
        ID3D11ShaderResourceView* none[5]{};ctx->PSSetShaderResources(0,5,none);
    }
    void renderClock(){
        postcard(clock.now,clock.weather);
        if(!clock.fading){ctx->CopyResource(final.tex.Get(),atmospheric.tex.Get());return;}
        ctx->CopyResource(outgoing.tex.Get(),atmospheric.tex.Get());postcard(clock.incoming,clock.weather);
        studio.site[3]=ease(float(clock.phase/JourneyClock::fadeSeconds));lights();bindTarget(final,w,h);
        ID3D11ShaderResourceView* source[]={outgoing.srv.Get(),atmospheric.srv.Get()};ctx->PSSetShaderResources(0,2,source);quad(blendPS.Get());ctx->OMSetRenderTargets(0,nullptr,nullptr);
    }
    void frame(double t,uint32_t seed){
        if(!initialized)init(seed);
        double delta=previous<0?0:std::max(0.,t-previous);previous=t;clock.tick(delta);renderClock();
    }
    std::wstring titleText()const{
        std::string name=title(clock.now.card.story);
        std::wstring s=L"Christmas Lantern II - ";s.append(name.begin(),name.end());
        if(clock.fading)s+=L" (crossfading)";
        if(labelUntil>clock.weather&&!cueLabel.empty())s+=L" - "+cueLabel;
        return s;
    }
};
}
