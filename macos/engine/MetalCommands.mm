#include "MetalCommands.hpp"
#include <memory>

namespace {
std::runtime_error failure(const std::string& action,NSError *error=nil){
    return std::runtime_error(error ? action+": "+error.localizedDescription.UTF8String : action);
}
void complete(id<MTLCommandBuffer> cb){
    [cb commit];
    [cb waitUntilCompleted];
    if(cb.status!=MTLCommandBufferStatusCompleted)
        throw failure(cb.label.UTF8String ?: "Metal command buffer",cb.error);
}
NSURL* namedFile(NSURL* root,NSString* folder,int number,NSString* ext){
    return [[root URLByAppendingPathComponent:folder isDirectory:YES]
            URLByAppendingPathComponent:[NSString stringWithFormat:@"%d.%@",number,ext]];
}
}

namespace wpmac {
NSData* resourceData(NSURL* root,int number){
    NSError *error=nil;
    NSData *data=[[NSData alloc] initWithContentsOfURL:namedFile(root,@"runtime",number,@"bin")
                                              options:NSDataReadingMappedIfSafe error:&error];
    if(!data.length)throw failure("Read runtime/"+std::to_string(number)+".bin",error);
    return data;
}
}

ID3D11Device::ID3D11Device(wpmac::Host host):metal(host.device),root(host.resources){
    if(!metal||!root.isFileURL)throw failure("A Metal device and a bundle Resources URL are required");
    queue=[metal newCommandQueue];
    if(!queue)throw failure("Create Metal command queue");
    queue.label=@"Winter Postcards";
    layout=[MTLVertexDescriptor vertexDescriptor];
    const MTLVertexFormat formats[]={MTLVertexFormatFloat3,MTLVertexFormatFloat3,MTLVertexFormatFloat2,
                                     MTLVertexFormatFloat4,MTLVertexFormatUChar4};
    const NSUInteger offsets[]={0,12,24,32,48};
    for(unsigned i=0;i<5;i++){
        layout.attributes[i].format=formats[i];
        layout.attributes[i].offset=offsets[i];
        layout.attributes[i].bufferIndex=30;
    }
    layout.layouts[30].stride=52;
    MTLSamplerDescriptor *sd=[MTLSamplerDescriptor new];
    sd.sAddressMode=sd.tAddressMode=sd.rAddressMode=MTLSamplerAddressModeClampToEdge;
    sd.minFilter=sd.magFilter=MTLSamplerMinMagFilterLinear;
    sd.mipFilter=MTLSamplerMipFilterLinear;sd.maxAnisotropy=8;
    sampler=[metal newSamplerStateWithDescriptor:sd];
    zeros=[metal newBufferWithLength:8192 options:MTLResourceStorageModeShared];
    if(!sampler||!zeros)throw failure("Allocate Metal default resource bindings");
    std::memset(zeros.contents,0,zeros.length);
    MTLTextureDescriptor *td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                                                width:1 height:1 mipmapped:NO];
    td.storageMode=MTLStorageModePrivate;
    blank=[metal newTextureWithDescriptor:td];
    if(!blank)throw failure("Create zero texture");
    uint32_t zero=0;D3D11_SUBRESOURCE_DATA init{&zero,4,0};upload(blank,&init);
}

void ID3D11Device::loadShader(int number,bool vertex,ID3D11VertexShader** out){
    @autoreleasepool {
        NSError *err=nil;
        auto url=namedFile(root,@"shaders",number,@"metallib");
        auto lib=[metal newLibraryWithURL:url error:&err];
        if(!lib)throw failure("Load "+std::string(url.lastPathComponent.UTF8String),err);
        auto fn=[lib newFunctionWithName:@"main0"];
        if(!fn||fn.functionType!=(vertex?MTLFunctionTypeVertex:MTLFunctionTypeFragment))
            throw failure("Missing or incorrect main0 in "+std::string(url.lastPathComponent.UTF8String));
        auto shader=std::make_unique<ID3D11VertexShader>();
        shader->fn=fn;shader->number=number;*out=shader.release();
    }
}

HRESULT ID3D11Device::CreateBuffer(const D3D11_BUFFER_DESC* d,const D3D11_SUBRESOURCE_DATA* src,ID3D11Buffer** out){
    auto b=std::make_unique<ID3D11Buffer>();b->length=d->ByteWidth;
    if(!d->ByteWidth)throw failure("Empty Metal buffer");
    if(d->BindFlags&D3D11_BIND_CONSTANT_BUFFER){
        if(d->ByteWidth>zeros.length)throw failure("Uniform block exceeds default binding size");
        b->data=zeros;
    }else{
        if(!src)throw failure("Missing mesh data");
        b->data=[metal newBufferWithBytes:src->pSysMem length:d->ByteWidth options:MTLResourceStorageModeShared];
        if(!b->data)throw failure("Allocate "+std::to_string(d->ByteWidth)+"-byte mesh buffer");
    }
    *out=b.release();return 0;
}

HRESULT ID3D11Device::CreateTexture2D(const D3D11_TEXTURE2D_DESC* d,const D3D11_SUBRESOURCE_DATA* src,ID3D11Texture2D** out){
    @autoreleasepool {
        MTLPixelFormat format;
        switch(d->Format){
        case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:format=MTLPixelFormatRGBA8Unorm_sRGB;break;
        case DXGI_FORMAT_R8G8B8A8_UNORM:format=MTLPixelFormatRGBA8Unorm;break;
        case DXGI_FORMAT_R16G16B16A16_UINT:format=MTLPixelFormatRGBA16Uint;break;
        case DXGI_FORMAT_D24_UNORM_S8_UINT:format=MTLPixelFormatDepth32Float;break;
        default:throw failure("Unsupported Metal texture format");
        }
        auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:d->Width height:d->Height
                                                                  mipmapped:d->MipLevels==0];
        desc.storageMode=MTLStorageModePrivate;
        desc.usage=MTLTextureUsageUnknown;
        if(d->BindFlags&D3D11_BIND_SHADER_RESOURCE)desc.usage|=MTLTextureUsageShaderRead;
        // The D3D mip generator requires BIND_RENDER_TARGET; Metal's blitter does not.
        if((d->BindFlags&(D3D11_BIND_DEPTH_STENCIL|D3D11_BIND_RENDER_TARGET))&&d->MipLevels!=0)
            desc.usage|=MTLTextureUsageRenderTarget;
        if(d->ArraySize>1){desc.textureType=MTLTextureType2DArray;desc.arrayLength=d->ArraySize;}
        if(d->SampleDesc.Count>1){desc.textureType=MTLTextureType2DMultisample;desc.sampleCount=d->SampleDesc.Count;}
        auto t=std::make_unique<ID3D11Texture2D>();t->tex=[metal newTextureWithDescriptor:desc];
        if(!t->tex)throw failure("Allocate "+std::to_string(d->Width)+"x"+std::to_string(d->Height)+" Metal texture");
        if(src)upload(t->tex,src);
        *out=t.release();
    }
    return 0;
}

void ID3D11Device::beginUpload(NSUInteger bytes){
    if(transfer&&pendingBytes+bytes>32*1024*1024)flushUploads();
    if(!transfer){
        transfer=[queue commandBuffer];transfer.label=@"Upload postcard art";
        blit=[transfer blitCommandEncoder];
        if(!blit)throw failure("Create Metal upload encoder");
    }
    pendingBytes+=bytes;
}
void ID3D11Device::upload(id<MTLTexture> tex,const D3D11_SUBRESOURCE_DATA* sub){
    const NSUInteger bpp=tex.pixelFormat==MTLPixelFormatRGBA16Uint?8:4;
    const NSUInteger row=tex.width*bpp,pitch=(row+255)&~NSUInteger(255);
    const NSUInteger slice=pitch*tex.height,length=slice*tex.arrayLength;
    beginUpload(length);
    auto staging=[metal newBufferWithLength:length options:MTLResourceStorageModeShared|MTLResourceCPUCacheModeWriteCombined];
    if(!staging)throw failure("Allocate Metal texture upload staging buffer");
    for(NSUInteger i=0;i<tex.arrayLength;i++){
        const auto* src=static_cast<const uint8_t*>(sub[i].pSysMem);
        auto* dst=static_cast<uint8_t*>(staging.contents)+i*slice;
        if(!src||sub[i].SysMemPitch<row)throw failure("Invalid texture upload row");
        if(pitch==row&&row==sub[i].SysMemPitch)std::memcpy(dst,src,slice);
        else for(NSUInteger y=0;y<tex.height;y++)std::memcpy(dst+pitch*y,src+size_t(sub[i].SysMemPitch)*y,row);
        [blit copyFromBuffer:staging sourceOffset:i*slice sourceBytesPerRow:pitch sourceBytesPerImage:slice
                  sourceSize:MTLSizeMake(tex.width,tex.height,1) toTexture:tex destinationSlice:i
            destinationLevel:0 destinationOrigin:MTLOriginMake(0,0,0)];
    }
}
void ID3D11Device::mips(id<MTLTexture> tex){
    if(tex.mipmapLevelCount>1){beginUpload(0);[blit generateMipmapsForTexture:tex];}
}
void ID3D11Device::flushUploads(){
    if(!transfer)return;
    [blit endEncoding];blit=nil;
    auto cb=transfer;transfer=nil;pendingBytes=0;complete(cb);
}

HRESULT ID3D11Device::CreateDepthStencilState(const D3D11_DEPTH_STENCIL_DESC* d,ID3D11DepthStencilState** out){
    auto desc=[MTLDepthStencilDescriptor new];
    desc.depthCompareFunction=d->DepthEnable?MTLCompareFunctionLessEqual:MTLCompareFunctionAlways;
    desc.depthWriteEnabled=d->DepthEnable&&d->DepthWriteMask!=0;
    auto s=std::make_unique<ID3D11DepthStencilState>();s->state=[metal newDepthStencilStateWithDescriptor:desc];
    if(!s->state)throw failure("Create Metal depth state");
    *out=s.release();return 0;
}
id<MTLRenderPipelineState> ID3D11Device::pipeline(ID3D11VertexShader* vs,ID3D11PixelShader* ps,id<MTLTexture> color,id<MTLTexture> depth,bool blend){
    const Key key{vs->number,ps->number,color.pixelFormat,depth.pixelFormat,color.sampleCount,blend};
    auto found=pipelines.find(key);if(found!=pipelines.end())return found->second;
    MTLRenderPipelineDescriptor *d=[MTLRenderPipelineDescriptor new];
    d.label=[NSString stringWithFormat:@"Postcard VS %d / PS %d",vs->number,ps->number];
    d.vertexFunction=vs->fn;d.fragmentFunction=ps->fn;
    if(vs->number!=104)d.vertexDescriptor=layout;
    d.rasterSampleCount=color.sampleCount;
    d.depthAttachmentPixelFormat=depth?depth.pixelFormat:MTLPixelFormatInvalid;
    auto ca=d.colorAttachments[0];ca.pixelFormat=color.pixelFormat;
    if(blend){
        ca.blendingEnabled=YES;
        ca.sourceRGBBlendFactor=MTLBlendFactorSourceAlpha;
        ca.sourceAlphaBlendFactor=MTLBlendFactorOne;
        ca.destinationRGBBlendFactor=ca.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
    }
    NSError *error=nil;
    auto p=[metal newRenderPipelineStateWithDescriptor:d error:&error];
    if(!p)throw failure(d.label.UTF8String,error);
    pipelines.emplace(key,p);return p;
}

void ID3D11DeviceContext::begin(){
    if(command)throw failure("Metal frame already open");
    command=[dev->queue commandBuffer];command.label=@"Render Winter Postcards frame";
    if(!command)throw failure("Create Metal frame command buffer");
    slab=cursor=0;
}
void ID3D11DeviceContext::finish(){
    endPass();auto cb=command;command=nil;complete(cb);
}
void ID3D11DeviceContext::cancel(){
    if(encoder)[encoder endEncoding];
    encoder=nil;color=nil;depth=nil;resolve=nil;command=nil;
}
void ID3D11DeviceContext::OMSetRenderTargets(UINT n,ID3D11RenderTargetView* const* targets,ID3D11DepthStencilView* z){
    endPass();
    if(n){color=targets[0]->tex;resolve=targets[0]->resolve;depth=z?z->tex:nil;clear={0,0,0,0};}
}
void ID3D11DeviceContext::ClearRenderTargetView(ID3D11RenderTargetView*,const float* rgba){
    clear=MTLClearColorMake(rgba[0],rgba[1],rgba[2],rgba[3]);
}
void ID3D11DeviceContext::RSSetViewports(UINT,const D3D11_VIEWPORT* v){
    viewport={v->TopLeftX,v->TopLeftY,v->Width,v->Height,v->MinDepth,v->MaxDepth};
    if(encoder)[encoder setViewport:viewport];
}
void ID3D11DeviceContext::startPass(){
    if(encoder)return;
    if(!color||!command)throw failure("Metal draw outside a render pass");
    auto p=[MTLRenderPassDescriptor renderPassDescriptor];
    auto c=p.colorAttachments[0];c.texture=color;c.loadAction=MTLLoadActionClear;c.clearColor=clear;
    c.storeAction=resolve?MTLStoreActionMultisampleResolve:MTLStoreActionStore;c.resolveTexture=resolve;
    if(depth){
        auto z=p.depthAttachment;z.texture=depth;z.loadAction=MTLLoadActionClear;z.clearDepth=1;
        z.storeAction=MTLStoreActionDontCare;
    }
    encoder=[command renderCommandEncoderWithDescriptor:p];
    if(!encoder)throw failure("Create Metal render pass");
    [encoder setViewport:viewport];
    [encoder setCullMode:MTLCullModeNone];
    [encoder setFrontFacingWinding:MTLWindingClockwise];
    [encoder setFragmentSamplerState:dev->sampler atIndex:0];
    dirt=0xffff;boundPipeline=nil;boundDepth=nil;vBound.fill(nil);pBound.fill(nil);
}
void ID3D11DeviceContext::endPass(){
    if(!color)return;
    // Even an empty reflection/shadow pass must clear the previous postcard.
    startPass();[encoder endEncoding];encoder=nil;color=nil;depth=nil;resolve=nil;
}
void ID3D11DeviceContext::PSSetShaderResources(UINT first,UINT n,ID3D11ShaderResourceView* const* views){
    for(UINT i=0;i<n;i++){
        auto tex=views[i]?views[i]->tex:nil;
        if(textures.at(first+i)!=tex){textures[first+i]=tex;dirt|=NSUInteger(1)<<(first+i);}
    }
}
void ID3D11DeviceContext::VSSetConstantBuffers(UINT first,UINT n,ID3D11Buffer* const* buffers){
    for(UINT i=0;i<n;i++)vConstants.at(first+i)=buffers[i];
}
void ID3D11DeviceContext::PSSetConstantBuffers(UINT first,UINT n,ID3D11Buffer* const* buffers){
    for(UINT i=0;i<n;i++)pConstants.at(first+i)=buffers[i];
}
HRESULT ID3D11DeviceContext::Map(ID3D11Buffer* b,UINT,UINT,UINT,D3D11_MAPPED_SUBRESOURCE* m){
    // DISCARD means old constants remain visible to previously encoded draws,
    // including the outgoing half of a crossfade. Synchronous frames reuse slabs.
    constexpr NSUInteger block=1024*1024;
    if(!command||b->length>block)throw failure("Invalid Metal uniform allocation");
    if(cursor+b->length>block){++slab;cursor=0;}
    if(slab==arena.size()){
        auto a=[dev->metal newBufferWithLength:block options:MTLResourceStorageModeShared|MTLResourceCPUCacheModeWriteCombined];
        if(!a)throw failure("Allocate Metal uniform arena");
        arena.push_back(a);
    }
    b->data=arena[slab];b->offset=cursor;m->pData=static_cast<uint8_t*>(b->data.contents)+cursor;
    cursor+=(b->length+255)&~NSUInteger(255);return 0;
}
void ID3D11DeviceContext::ResolveSubresource(ID3D11Texture2D* dst,UINT,ID3D11Texture2D* src,UINT,UINT){
    if(dst->tex!=src->resolve)throw failure("Mismatched Metal MSAA resolve target");
}
void ID3D11DeviceContext::CopyResource(ID3D11Texture2D* dst,ID3D11Texture2D* src){
    endPass();
    auto b=[command blitCommandEncoder];if(!b)throw failure("Create Metal copy encoder");
    [b copyFromTexture:src->tex sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0)
            sourceSize:MTLSizeMake(src->tex.width,src->tex.height,1)
             toTexture:dst->tex destinationSlice:0 destinationLevel:0 destinationOrigin:MTLOriginMake(0,0,0)];
    [b endEncoding];
}
void ID3D11DeviceContext::prepare(){
    startPass();auto p=dev->pipeline(vs,ps,color,depth,alphaBlend);
    if(p!=boundPipeline){[encoder setRenderPipelineState:p];boundPipeline=p;}
    auto ds=depth?depthState:nil;
    if(ds!=boundDepth){[encoder setDepthStencilState:ds];boundDepth=ds;}
    for(UINT i=0;i<5;i++){
        auto v=vConstants[i],f=pConstants[i];
        auto vb=v?v->data:dev->zeros,fb=f?f->data:dev->zeros;
        NSUInteger vo=v?v->offset:0,fo=f?f->offset:0;
        if(vBound[i]!=vb||vOffset[i]!=vo){
            [encoder setVertexBuffer:vb offset:vo atIndex:i];vBound[i]=vb;vOffset[i]=vo;
        }
        if(pBound[i]!=fb||pOffset[i]!=fo){
            [encoder setFragmentBuffer:fb offset:fo atIndex:i];pBound[i]=fb;pOffset[i]=fo;
        }
    }
    for(UINT i=0;dirt;i++)if(dirt&(NSUInteger(1)<<i)){
        auto tx=textures[i];
        // A D3D null SRV reads zero. Avoid even unused read/write aliases,
        // which are not permitted in a Metal render pass.
        [encoder setFragmentTexture:(tx&&tx!=color&&tx!=resolve?tx:dev->blank) atIndex:i];
        dirt&=~(NSUInteger(1)<<i);
    }
}
void ID3D11DeviceContext::DrawIndexed(UINT count,UINT first,int base){
    if(base)throw failure("Unsupported base vertex");
    prepare();[encoder setVertexBuffer:vertices->data offset:0 atIndex:30];
    [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:count indexType:MTLIndexTypeUInt32
                      indexBuffer:indices->data indexBufferOffset:size_t(first)*4];
}
void ID3D11DeviceContext::Draw(UINT count,UINT first){
    prepare();[encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:first vertexCount:count];
}
