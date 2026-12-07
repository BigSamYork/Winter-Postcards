#pragma once
#include "work.hpp"
#include "../RibbonRink/render.hpp"

namespace workshop {
struct Glacier : Renderer{
    using Renderer::Renderer;
    void frame(double elapsed,uint32_t seed,int omit=-1){
        frameWithGuests(elapsed,seed,omit,[](int){});
    }
    template<class GuestPass> void frameWithGuests(double elapsed,uint32_t seed,int omit,GuestPass guestPass,ID3D11ShaderResourceView* backdrop=nullptr,double lampClock=-1){
        float t=float(std::fmod(elapsed,cycle));
        std::array<Elf,2> crew;auto p=poses({actors[0].bind,actors[1].bind},t,crew);
        if(omit>=0)p[2].bones[2+omit].offset.y=-30;
        params.viewport[0]=lampClock<0?t:float(lampClock);params.viewport[1]=float((seed+uint32_t(elapsed/cycle))%4);
        auto l=ladder(t);
        for(int i=0;i<6;i++){
            V point=tree+(i<4?crew[i/2].feet[i%2]:l.at(0,(i==4?.15f:-.15f)));
            float* q=params.contacts[i];q[0]=point.x;q[1]=point.y;q[2]=point.z;
        }
        bindTarget(shade,w/2,h/2);figures(p,2);guestPass(2);
        if(!backdrop)backdrop=textures[2].Get();
        bindTarget(scene,w,h);ctx->PSSetShaderResources(2,1,&backdrop);figures(p,0);guestPass(0);
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
        if(samples>1)ctx->ResolveSubresource(people.tex.Get(),0,scene.tex.Get(),0,DXGI_FORMAT_R8G8B8A8_UNORM_SRGB);
        else ctx->CopyResource(people.tex.Get(),scene.tex.Get());
        bindTarget(final,w,h);ID3D11ShaderResourceView* layers[]{backdrop,textures[3].Get(),nullptr,shade.srv.Get(),people.srv.Get()};
        ctx->PSSetShaderResources(0,5,layers);quad(icePS.Get());ctx->OMSetRenderTargets(0,nullptr,nullptr);
    }
};
inline void inspect(const std::filesystem::path& dir){
    std::filesystem::create_directories(dir);std::ofstream log(dir/L"study.txt");
    if(!log)throw std::runtime_error("Cannot write the workshop study log");
    Glacier engine(nullptr,1280,600);log<<"GPU: "<<std::filesystem::path(engine.gpu).u8string()<<"; "<<engine.samples<<"x MSAA\n";
    std::array<Bind,2> cast{engine.actors[0].bind,engine.actors[1].bind};
    float worstSeat=0,carry=0,release=0,boots=0,transfer=0,slip=0,maxHand=0,maxFoot=0;int grounded=0;float per[15]{};
    std::array<Elf,2> previous{};
    float carryTime=0,jumpTime=0;int carryWho=0,carryHand=0,jumpWho=0,jumpHand=0;V missed{},wanted{};
    for(int frame=0;frame<int(cycle*60);frame++){
        float t=frame/60.f;std::array<Elf,2> crew;auto p=poses(cast,t,crew);auto l=ladder(t);
        if(t<=70||(t>=89&&t<=164))worstSeat=std::max(worstSeat,len(l.at(length)-hooks[14]));
        for(int w=0;w<2;w++){
            auto& e=crew[w];for(int k=0;k<2;k++){
                auto point=tree+e.feet[k];
                if(point.y<-.001f)throw std::runtime_error("Boot pierced the snow surface");
                if(point.y<.004f){
                    int x=int(640+1050*point.x/(-point.z)),y=int(170+2362.5f/(-point.z));
                    if(y<0||y>=600||(x>=0&&x<1280&&engine.iceFootprint[y*1280+x]<220))
                        throw std::runtime_error("Footstep outside the Glacier snow terrace");
                    ++grounded;
                }else if(onLadder(t,w)&&climbing(t,w)>.99f){
                    float level=climbing(t,w);float f=sat(2*(level-std::floor(level))-k);
                    if(f==0||f==1){
                        auto socket=l.at((std::floor(level)+f)*rung,k?.062f:-.062f);
                        boots=std::max(boots,len(e.feet[k]-socket));
                    }
                }
                if((t>=70&&t<=89)||t>=164){auto grip=l.at(k?.67f:.89f,(w?-1.f:1.f)*.15f,.010f);
                    if(len(grip-e.hands[k])>carry){carry=len(grip-e.hands[k]);carryTime=t;carryWho=w;carryHand=k;missed=e.hands[k];wanted=grip;}}
                if(frame){
                    float step=len(e.hands[k]-previous[w].hands[k]);
                    if(step>maxHand){maxHand=step;jumpTime=t;jumpWho=w;jumpHand=k;}
                    maxFoot=std::max(maxFoot,len(e.feet[k]-previous[w].feet[k]));
                    if(!onLadder(t,w)&&!onLadder(t-1/60.f,w)&&e.feet[k].y<.0001f&&previous[w].feet[k].y<.0001f)
                        slip=std::max(slip,len(e.feet[k]-previous[w].feet[k]));
                }
            }
        }
        if(t>127.85&&t<128.55f)transfer=std::max(transfer,len(crew[0].hands[starHand(0)]+V{0,.05f,0}-crew[1].hands[starHand(1)]));
        previous=crew;
        for(int i=0;i<15;i++){float age=t-schedule[i];auto& e=crew[worker(i)];
            if(age>=2.48f&&age<3.17f)per[i]=std::max(per[i],len(e.hands[e.hand]-hooks[i]));
            if(age>=2.73f&&len(p[2].bones[i+2].offset-hooks[i])>.00001f)
                throw std::runtime_error("A placed ornament did not remain on its original branch");
        }
    }
    for(int i=0;i<15;i++){log<<"Branch "<<i<<": max hook/mitten error "<<per[i]<<" m\n";release=std::max(release,per[i]);}
    log<<"Worst carry at "<<carryTime<<" elf/hand "<<carryWho<<"/"<<carryHand<<": "<<missed.x<<","<<missed.y<<","<<missed.z<<" -> "<<wanted.x<<","<<wanted.y<<","<<wanted.z<<"\n";
    log<<"Crown gap "<<worstSeat<<" m; planted rung error "<<boots<<" m; four-hand carry grip error "<<carry<<" m; ground contacts "<<grounded<<"\n"<<std::flush;
    log<<"Star handoff error "<<transfer<<" m; ground slip "<<slip<<" m; maximum 1/60 s hand and foot displacement "<<maxHand<<", "<<maxFoot<<" m.\n"<<std::flush;
    log<<"Fastest hand: "<<jumpTime<<" s, elf "<<jumpWho<<", hand "<<jumpHand<<"\n"<<std::flush;
    for(int i=0;i<9;i++){float t=std::array<float,9>{4.1f,16.1f,34.9f,52.9f,78.8f,108.8f,128.28f,141.73f,182.5f}[i];
        engine.frame(t,1);engine.bmp(dir/(L"view"+std::to_wstring(i)+L".bmp"));}
    if(worstSeat>.008||boots>.013||carry>.012||release>.016||transfer>.025||slip>.015||maxHand>.10||maxFoot>.075||!grounded)throw std::runtime_error("Workshop contact check failed; see study.txt");
    for(int i=0;i<15;i++){engine.frame(182.5,1,i);engine.bmp(dir/(L"omit"+std::to_wstring(i)+L".bmp"));}
    for(int i=0;i<280;i++){float t=std::array<float,7>{.55f,32.6f,75.6f,97.8f,125.9f,138.9f,179.2f}[i/40]+(i%40)/12.f;
        engine.frame(t,1);engine.bmp(dir/(L"motion"+std::to_wstring(i)+L".bmp"));}
}
}
