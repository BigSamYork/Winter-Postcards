#include "WPShow.hpp"
#define WP_METAL 1
#include "../../Code/WinterJourney/journey.hpp"

namespace wpmac {
static_assert(sizeof(rink::Params)==992 && sizeof(winter::Studio)==112);
struct Show::Impl {
    winter::Journey run;
    bool paused=false;
    double previous=-1,elapsed=0;
    uint32_t routeSeed;
    Impl(Host host,int w,int h,uint32_t seed):run(host,w,h),routeSeed(seed){
        run.device->flushUploads();
        run.init(seed);
    }
    void validate(id<MTLTexture> output) const {
        if(!output||output.device!=run.device->metal||output.textureType!=MTLTextureType2D||
           output.pixelFormat!=MTLPixelFormatBGRA8Unorm_sRGB||output.sampleCount!=1||
           (output.usage!=MTLTextureUsageUnknown&&!(output.usage&MTLTextureUsageRenderTarget)))
            throw std::runtime_error("Output must be a single-sample, BGRA8Unorm_sRGB Metal render target on the show's device");
    }
    void display(id<MTLTexture> output,bool garage,ID3D11ShaderResourceView* image){
        ID3D11RenderTargetView view;view.tex=output;auto *ptr=&view;
        run.ctx->OMSetRenderTargets(1,&ptr,nullptr);
        const float black[]={0,0,0,1};run.ctx->ClearRenderTargetView(ptr,black);
        float w=float(output.width),h=float(output.height),frameH=garage?800.f:600.f;
        float k=std::min(w/1280.f,h/frameH);
        run.viewportAt((w-1280*k)*.5f,(h-frameH*k)*.5f+(garage?200*k:0),1280*k,600*k);
        run.ctx->PSSetShaderResources(0,1,&image);
        run.quad(run.copyPS.Get());
        run.ctx->OMSetRenderTargets(0,nullptr,nullptr);
        ID3D11ShaderResourceView* none=nullptr;run.ctx->PSSetShaderResources(0,1,&none);
        run.ctx->finish();
    }
};

Show::Show(id<MTLDevice> device,NSURL *resources,int width,int height,uint32_t seed){
    if(width<2||height<2)throw std::runtime_error("Invalid internal Metal render size");
    @autoreleasepool {impl=std::make_unique<Impl>(Host{device,resources},width,height,seed);}
}
Show::~Show()=default;
id<MTLCommandQueue> Show::queue()const{return impl->run.device->queue;}
void Show::frame(double wallSeconds,id<MTLTexture> output){
    @autoreleasepool {
        auto& i=*impl;auto& r=i.run;
        if(!std::isfinite(wallSeconds)||wallSeconds<0)throw std::runtime_error("Invalid wall clock");
        i.validate(output);
        if(i.previous>=0&&!i.paused)i.elapsed+=std::max(0.,wallSeconds-i.previous);
        i.previous=wallSeconds;
        r.ctx->begin();
        try {r.frame(i.elapsed,i.routeSeed);i.display(output,garage,r.final.srv.Get());}
        catch(...){r.ctx->cancel();throw;}
    }
}
void Show::sample(int story,int plate,double clock,uint32_t seed,id<MTLTexture> output){
    @autoreleasepool {
        auto& i=*impl;auto& r=i.run;
        if(story<0||story>int(winter::Story::ShoreSkate)||plate<1||size_t(plate)>=r.plates.size()||
           !r.plates[plate].color||!std::isfinite(clock)||clock<0)
            throw std::runtime_error("Invalid postcard sample: story, plate or clock");
        i.validate(output);
        auto params=r.params;auto studio=r.studio;auto key=r.clock.key;
        struct Restore {
            winter::Journey& r;rink::Params p;winter::Studio s;uint32_t key;
            ~Restore(){r.params=p;r.studio=s;r.clock.key=key;}
        } restore{r,params,studio,key};
        r.ctx->begin();
        try {
            r.params={};r.studio={};r.clock.key=seed;r.upload();
            ID3D11ShaderResourceView* none[16]{};r.ctx->PSSetShaderResources(0,16,none);
            r.postcard({{winter::Story(story),plate,seed},clock},clock);
            i.display(output,garage,r.atmospheric.srv.Get());
        }catch(...){r.ctx->cancel();throw;}
    }
}
void Show::key(char key){
    auto& i=*impl;
    if(key>='a'&&key<='z')key=char(key-('a'-'A'));
    if(key=='G'){garage=!garage;return;}
    if(key=='P'){i.paused=!i.paused;i.previous=-1;return;}
    i.run.control(static_cast<unsigned char>(key),nullptr);
}
std::string Show::status()const{
    auto wide=impl->run.titleText();
    std::string text(wide.begin(),wide.end());
    if(impl->paused)text+=" (paused)";
    return text;
}
}
