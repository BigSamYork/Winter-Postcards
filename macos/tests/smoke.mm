#import <AppKit/AppKit.h>
#import <Metal/Metal.h>
#import <ImageIO/ImageIO.h>
#import <ScreenSaver/ScreenSaver.h>
#import "../Stage.h"
#include "../engine/WPShow.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace {
constexpr int w=640,h=300,cols=6,rows=7;
using Pixels=std::vector<uint8_t>;
struct Probe {
    id<MTLTexture> output;
    id<MTLBuffer> staging;
    wpmac::Show show;
    Probe(id<MTLDevice> device,NSURL *resources):show(device,resources,w,h,2033) {
        auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm_sRGB
                    width:w height:h mipmapped:NO];
        d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
        d.storageMode=MTLStorageModePrivate;
        output=[device newTextureWithDescriptor:d];
        staging=[device newBufferWithLength:4*w*h options:MTLResourceStorageModeShared];
        if(!output||!staging) throw std::runtime_error("Cannot allocate GPU test target");
    }
    Pixels pixels() {
        id<MTLCommandBuffer> cb=[show.queue() commandBuffer];
        id<MTLBlitCommandEncoder> blit=[cb blitCommandEncoder];
        [blit copyFromTexture:output sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0)
                   sourceSize:MTLSizeMake(w,h,1) toBuffer:staging destinationOffset:0
         destinationBytesPerRow:w*4 destinationBytesPerImage:w*h*4];
        [blit endEncoding];[cb commit];[cb waitUntilCompleted];
        if(cb.status!=MTLCommandBufferStatusCompleted)
            throw std::runtime_error(cb.error.localizedDescription.UTF8String ?: "Metal readback failed");
        auto *p=static_cast<uint8_t*>(staging.contents);
        return {p,p+4*w*h};
    }
    Pixels sample(int story,int plate,double clock,unsigned seed) {
        show.sample(story,plate,clock,seed,output);
        return pixels();
    }
};
int different(const Pixels& a,const Pixels& b,int threshold) {
    int count=0;for(size_t i=0;i<a.size();i+=4)
        if(std::max({std::abs(a[i]-b[i]),std::abs(a[i+1]-b[i+1]),std::abs(a[i+2]-b[i+2])})>threshold)++count;
    return count;
}
void saveSheet(const Pixels& pixels,NSURL *url){
    constexpr int width=cols*w/2,height=rows*h/2;
    NSData *data=[NSData dataWithBytes:pixels.data() length:pixels.size()];
    CGDataProviderRef provider=CGDataProviderCreateWithCFData((__bridge CFDataRef)data);
    CGColorSpaceRef colors=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGImageRef image=CGImageCreate(width,height,8,32,width*4,colors,
        CGBitmapInfo(kCGBitmapByteOrder32Little)|CGBitmapInfo(kCGImageAlphaNoneSkipFirst),
        provider,nullptr,false,kCGRenderingIntentDefault);
    CGImageDestinationRef dest=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("public.png"),1,nullptr);
    if(!image||!dest)throw std::runtime_error("Cannot create proof image");
    CGImageDestinationAddImage(dest,image,nullptr);
    bool ok=CGImageDestinationFinalize(dest);
    CFRelease(dest);CGImageRelease(image);CGColorSpaceRelease(colors);CGDataProviderRelease(provider);
    if(!ok)throw std::runtime_error("Cannot write proof image");
}
void checkSaver(NSString *path,bool live) {
    NSError *error=nil;
    NSBundle *bundle=[NSBundle bundleWithPath:path];
    if(!bundle||![bundle loadAndReturnError:&error]||![bundle.principalClass isSubclassOfClass:ScreenSaverView.class])
        throw std::runtime_error(error.localizedDescription.UTF8String ?: "Invalid ScreenSaver.framework principal class");
    auto *view=[(ScreenSaverView *)[bundle.principalClass alloc] initWithFrame:NSMakeRect(0,0,320,150) isPreview:YES];
    if(!view||!view.isPreview||view.animationTimeInterval<=0)throw std::runtime_error("Saver preview initialization failed");
    if(live){
        NSWindow *window=[[NSWindow alloc] initWithContentRect:view.frame styleMask:NSWindowStyleMaskBorderless backing:NSBackingStoreBuffered defer:NO];
        window.releasedWhenClosed=NO;window.contentView=view;[window orderFront:nil];
        WP143Stage *stage=(WP143Stage *)view.subviews.firstObject;
        if(![stage respondsToSelector:@selector(presentedFrame)])throw std::runtime_error("Missing native saver stage");
        [view startAnimation];
        double end=NSProcessInfo.processInfo.systemUptime+120;
        while(!stage.presentedFrame&&!stage.failureReason&&NSProcessInfo.processInfo.systemUptime<end) @autoreleasepool {
            [view animateOneFrame];[NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:.05]];
        }
        bool ok=stage.presentedFrame;NSString *reason=stage.failureReason;
        [view stopAnimation];[window orderOut:nil];
        if(!ok)throw std::runtime_error(reason.UTF8String ?: "Saver did not present a live preview frame");
        std::puts("Installed screensaver presented a live preview and stopped");
    }
    std::puts("ScreenSaver.framework loaded and instantiated the installed preview class");
}
}

int main(int argc,char **argv) {
    @autoreleasepool {
        if(argc!=4){std::fprintf(stderr,"Usage: smoke app-bundle saver-bundle proof.png\n");return 2;}
        try {
            [NSApplication sharedApplication];
            id<MTLDevice> device=MTLCreateSystemDefaultDevice();
            checkSaver([NSString stringWithUTF8String:argv[2]],device!=nil);
            NSBundle *app=[NSBundle bundleWithPath:[NSString stringWithUTF8String:argv[1]]];
            if(!app.resourceURL)throw std::runtime_error("Invalid application bundle");
            if(!device){
                std::puts("Renderer smoke: no virtual Metal device; GPU playback NOT exercised on this runner");
                return 77;
            }
            Probe probe(device,app.resourceURL);
            struct Cue{int story,plate;double t;unsigned seed;};
            std::vector<Cue> cues={{0,19,15,43},{1,23,19.09,23},{2,4,13,43},{3,29,2.71,43},{4,29,12,43},
                {5,11,4.97,43},{6,5,23.1,43},{7,25,19.46,43},{8,28,8.96,43},{9,24,1.7,43},
                {10,26,.48,43},{11,26,12,43},{12,4,6,43},{13,14,12,43},{14,4,4.3,43},
                {15,13,15,43},{16,22,128.2,43},{17,11,13,43},{18,21,4.7,43},{19,11,7.8,43},
                {20,30,8.3,43},{21,31,12.85,43},{22,20,12,43}};
            cues.push_back({1,29,17.,23});
            for(int plate:{1,2,3,5,6,7,8,9,10,12,14,15,16,17,18,20,21})cues.push_back({0,plate,7.8,43});
            Pixels sheet(4*(cols*w/2)*(rows*h/2),0);int slot=0;
            for(auto c:cues) @autoreleasepool {
                auto a=probe.sample(c.story,c.plate,c.t,c.seed);
                auto b=probe.sample(c.story,c.plate,c.t+(c.story?.6:3.7),c.seed);
                int motion=different(a,b,1),contrast=0;
                if(c.story) {
                    auto empty=probe.sample(0,c.plate,c.t,c.seed);
                    contrast=different(a,empty,10);
                }
                std::printf("story %d plate %d: changed %d pixels, %d versus quiet\n",c.story,c.plate,motion,contrast);
                for(int y=0;y<h/2;y++)for(int x=0;x<w/2;x++)
                    std::memcpy(&sheet[4*((y+(slot/cols)*(h/2))*(cols*w/2)+x+(slot%cols)*(w/2))],
                                &a[4*(y*2*w+x*2)],4);
                ++slot;
                if(motion<4||(c.story&&contrast<12))throw std::runtime_error("Missing or static postcard performance");
            }
            saveSheet(sheet,[NSURL fileURLWithPath:[NSString stringWithUTF8String:argv[3]]]);
            probe.show.frame(0,probe.output);auto a=probe.pixels();
            probe.show.key('P');probe.show.frame(2,probe.output);
            if(different(a,probe.pixels(),0)!=0)throw std::runtime_error("Paused frame changed");
            probe.show.key('P');probe.show.key('N');probe.show.frame(3,probe.output);
            if(different(a,probe.pixels(),8)<1000)throw std::runtime_error("Next card did not render");
            std::printf("Renderer smoke: all %zu regular postcards (23 live stories) on %s\n",cues.size(),device.name.UTF8String);
        }catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}
    }
}
