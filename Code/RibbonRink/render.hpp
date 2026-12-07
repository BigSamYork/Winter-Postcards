#pragma once
#include "skating.hpp"
#include "face_acting.hpp"
#ifdef WP_METAL
#include "../../macos/engine/MetalCommands.hpp"
#include "../../macos/engine/PackPNG.hpp"
#else
#include <d3d11.h>
#include <dxgi.h>
#include <wincodec.h>
#include <wrl/client.h>
#endif
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace rink {
using Microsoft::WRL::ComPtr;
inline void require(HRESULT hr,const char* why){
    if(FAILED(hr)){std::ostringstream msg;msg<<why<<" (HRESULT 0x"<<std::hex<<unsigned(hr)<<")";throw std::runtime_error(msg.str());}
}
struct Blob {
    const BYTE* data;size_t size;
#ifdef WP_METAL
    NSData *storage;
    Blob(NSURL *root,int id):storage(wpmac::resourceData(root,id)){
        data=static_cast<const BYTE*>(storage.bytes);size=storage.length;
    }
#else
    Blob(int id){
        auto res=FindResourceW(nullptr,MAKEINTRESOURCEW(id),RT_RCDATA);
        if(!res)throw std::runtime_error("Missing embedded rink resource.");
        data=static_cast<const BYTE*>(LockResource(LoadResource(nullptr,res)));size=SizeofResource(nullptr,res);
        if(!data||!size)throw std::runtime_error("Unreadable rink resource.");
    }
#endif
    const BYTE* take(size_t n){if(n>size)throw std::runtime_error("Truncated rink pack.");auto p=data;data+=n;size-=n;return p;}
    unsigned u32(){unsigned n;memcpy(&n,take(4),4);return n;}
};
struct Part {UINT count=0,albedo=0,detail=0,kind=0;ComPtr<ID3D11Buffer> vertices,indices;};
struct Actor {Bind bind;std::vector<Part> parts;V eye{};unsigned skin=0,eyes=0,brows=0;};
struct Target {ComPtr<ID3D11Texture2D> tex;ComPtr<ID3D11RenderTargetView> color;ComPtr<ID3D11ShaderResourceView> srv;ComPtr<ID3D11DepthStencilView> depth;};
struct Params {float joint[51][4];float place[4],pass[4],viewport[4],contacts[6][4],face[4],eye[4];};
struct Renderer {
    ComPtr<ID3D11Device> device;ComPtr<ID3D11DeviceContext> ctx;
#ifndef WP_METAL
    ComPtr<IWICImagingFactory> wic;
    ComPtr<IDXGISwapChain> swap;ComPtr<ID3D11RenderTargetView> windowRT;
#endif
    ComPtr<ID3D11VertexShader> meshVS,screenVS;ComPtr<ID3D11PixelShader> meshPS,icePS,copyPS;
    ComPtr<ID3D11InputLayout> layout;ComPtr<ID3D11SamplerState> sampler;ComPtr<ID3D11RasterizerState> raster;
    ComPtr<ID3D11DepthStencilState> depthOn,depthOff;
    ComPtr<ID3D11Buffer> constants;
    Target scene,reflection,shade,people,final;Params params{};std::vector<ComPtr<ID3D11ShaderResourceView>> textures;
    std::array<Actor,3> actors;int w,h,clientW=0,clientH=0;unsigned samples=1;bool garage=false;std::wstring gpu;
    std::vector<BYTE> iceFootprint;
    double actingTime=-1;uint32_t actingSeed=0;
#ifdef WP_METAL
    using Host=wpmac::Host;
    Blob asset(int id){return Blob(device->root,id);}
#else
    using Host=HWND;
    Blob asset(int id){return Blob(id);}
#endif
    void loadVS(int id,ComPtr<ID3D11VertexShader>& shader){
#ifdef WP_METAL
        device->loadShader(id,true,&shader);
#else
        Blob b(id);require(device->CreateVertexShader(b.data,b.size,nullptr,&shader),"Vertex shader");
#endif
    }
    void loadPS(int id,ComPtr<ID3D11PixelShader>& shader){
#ifdef WP_METAL
        device->loadShader(id,false,&shader);
#else
        Blob b(id);require(device->CreatePixelShader(b.data,b.size,nullptr,&shader),"Pixel shader");
#endif
    }
    explicit Renderer(Host hwnd,int width,int height):w(width),h(height){
#ifdef WP_METAL
        device.Attach(new ID3D11Device(hwnd));
        ctx.Attach(new ID3D11DeviceContext(device.Get()));
        samples=[hwnd.device supportsTextureSampleCount:4]?4:1;
#else
        D3D_FEATURE_LEVEL requested[]{D3D_FEATURE_LEVEL_11_0};D3D_FEATURE_LEVEL obtained{};
        require(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,requested,1,D3D11_SDK_VERSION,&device,&obtained,&ctx),
                "A Direct3D 11 graphics adapter is required");
        ComPtr<IDXGIDevice> dx;require(device.As(&dx),"DXGI device");ComPtr<IDXGIAdapter> adapter;
        require(dx->GetAdapter(&adapter),"DXGI adapter");DXGI_ADAPTER_DESC card{};require(adapter->GetDesc(&card),"GPU name");gpu=card.Description;
        if(hwnd){
            ComPtr<IDXGIFactory> factory;require(adapter->GetParent(IID_PPV_ARGS(&factory)),"DXGI factory");
            DXGI_SWAP_CHAIN_DESC desc{};desc.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;desc.SampleDesc.Count=1;
            desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;desc.BufferCount=2;desc.OutputWindow=hwnd;desc.Windowed=TRUE;
            desc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
            require(factory->CreateSwapChain(device.Get(),&desc,&swap),"Create display swap chain");
            require(factory->MakeWindowAssociation(hwnd,DXGI_MWA_NO_ALT_ENTER),"Configure display window");
        }
        require(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&wic)),"Windows image decoder");
        UINT quality=0;require(device->CheckMultisampleQualityLevels(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,4,&quality),"MSAA query");
        samples=quality?4:1;
#endif
        loadVS(102,meshVS);loadPS(103,meshPS);loadVS(104,screenVS);loadPS(105,icePS);loadPS(106,copyPS);
#ifndef WP_METAL
        D3D11_INPUT_ELEMENT_DESC elems[]{
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDWEIGHT",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,32,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDINDICES",0,DXGI_FORMAT_R8G8B8A8_UINT,0,48,D3D11_INPUT_PER_VERTEX_DATA,0}};
        Blob b(102);require(device->CreateInputLayout(elems,5,b.data,b.size,&layout),"Skinned input layout");
        D3D11_SAMPLER_DESC sd{};sd.Filter=D3D11_FILTER_ANISOTROPIC;sd.MaxAnisotropy=8;sd.MaxLOD=D3D11_FLOAT32_MAX;
        sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;sd.ComparisonFunc=D3D11_COMPARISON_NEVER;
        require(device->CreateSamplerState(&sd,&sampler),"Texture sampler");
        D3D11_RASTERIZER_DESC rs{};rs.CullMode=D3D11_CULL_NONE;rs.FillMode=D3D11_FILL_SOLID;rs.DepthClipEnable=TRUE;rs.MultisampleEnable=TRUE;
        require(device->CreateRasterizerState(&rs,&raster),"Rasterizer");
#endif
        D3D11_DEPTH_STENCIL_DESC ds{};ds.DepthEnable=TRUE;ds.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;ds.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
        require(device->CreateDepthStencilState(&ds,&depthOn),"Depth state");ds.DepthEnable=FALSE;
        require(device->CreateDepthStencilState(&ds,&depthOff),"Backdrop depth state");
        D3D11_BUFFER_DESC cb{};cb.ByteWidth=sizeof(params);cb.Usage=D3D11_USAGE_DYNAMIC;cb.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        cb.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;require(device->CreateBuffer(&cb,nullptr,&constants),"Pose buffer");
        scene=target(w,h,samples,true,false);reflection=target(w/2,h/2,1,true,true);
        shade=target(w/2,h/2,1,false,true);people=target(w,h,1,false,true);final=target(w,h,1,false,true);
        pack();
#ifdef WP_METAL
        if(samples>1)scene.tex->resolve=people.tex->tex;
#else
        ctx->RSSetState(raster.Get());ctx->PSSetSamplers(0,1,sampler.GetAddressOf());
#endif
        ctx->VSSetConstantBuffers(0,1,constants.GetAddressOf());ctx->PSSetConstantBuffers(0,1,constants.GetAddressOf());
#ifndef WP_METAL
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
#endif
    }
    Target target(int ww,int hh,UINT ms,bool depth,bool sample){
        Target rt;D3D11_TEXTURE2D_DESC d{};d.Width=ww;d.Height=hh;d.MipLevels=d.ArraySize=1;d.SampleDesc.Count=ms;
        d.Format=DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;d.BindFlags=D3D11_BIND_RENDER_TARGET|(sample?D3D11_BIND_SHADER_RESOURCE:0);
        require(device->CreateTexture2D(&d,nullptr,&rt.tex),"Render target");
        require(device->CreateRenderTargetView(rt.tex.Get(),nullptr,&rt.color),"Color target view");
        if(sample)require(device->CreateShaderResourceView(rt.tex.Get(),nullptr,&rt.srv),"Target sampler");
        if(depth){d.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;d.BindFlags=D3D11_BIND_DEPTH_STENCIL;ComPtr<ID3D11Texture2D> z;
            require(device->CreateTexture2D(&d,nullptr,&z),"Depth buffer");require(device->CreateDepthStencilView(z.Get(),nullptr,&rt.depth),"Depth view");}
        return rt;
    }
    ComPtr<ID3D11ShaderResourceView> texture(const BYTE* bytes,UINT size,bool color,bool keepFootprint){
#ifdef WP_METAL
        UINT ww,hh;auto pixels=wpmac::decodePNG(bytes,size,ww,hh);
#else
        ComPtr<IWICStream> stream;require(wic->CreateStream(&stream),"Image stream");
        require(stream->InitializeFromMemory(const_cast<BYTE*>(bytes),size),"Embedded image");
        ComPtr<IWICBitmapDecoder> dec;require(wic->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnDemand,&dec),"Decode PNG");
        ComPtr<IWICBitmapFrameDecode> img;require(dec->GetFrame(0,&img),"PNG frame");
        ComPtr<IWICFormatConverter> cv;require(wic->CreateFormatConverter(&cv),"RGBA converter");
        require(cv->Initialize(img.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom),"RGBA pixels");
        UINT ww,hh;require(cv->GetSize(&ww,&hh),"PNG size");if(!ww||!hh||ww>4096||hh>4096)throw std::runtime_error("Invalid texture dimensions");
        std::vector<BYTE> pixels(size_t(ww)*hh*4);require(cv->CopyPixels(nullptr,ww*4,UINT(pixels.size()),pixels.data()),"Read image");
#endif
        if(keepFootprint){
            if(ww!=1280||hh!=600)throw std::runtime_error("Incorrect ice placement mask dimensions");
            iceFootprint.resize(size_t(ww)*hh);for(size_t i=0;i<iceFootprint.size();i++)iceFootprint[i]=pixels[4*i+2];
        }
        D3D11_TEXTURE2D_DESC d{};d.Width=ww;d.Height=hh;d.MipLevels=0;d.ArraySize=d.SampleDesc.Count=1;
        d.Format=color?DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:DXGI_FORMAT_R8G8B8A8_UNORM;
        d.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;d.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
        ComPtr<ID3D11Texture2D> tx;require(device->CreateTexture2D(&d,nullptr,&tx),"Texture allocation");
        ctx->UpdateSubresource(tx.Get(),0,nullptr,pixels.data(),ww*4,0);
        ComPtr<ID3D11ShaderResourceView> view;require(device->CreateShaderResourceView(tx.Get(),nullptr,&view),"Texture view");ctx->GenerateMips(view.Get());return view;
    }
    void loadLibrary(int resource,bool original,std::vector<Actor>& models,std::vector<ComPtr<ID3D11ShaderResourceView>>& maps){
        auto b=asset(resource);if(memcmp(b.take(8),original?"RINK2026":"WINTER01",8))throw std::runtime_error("Unexpected art pack version");
        UINT n=b.u32();if(n<(original?4u:2u)||n>512)throw std::runtime_error("Invalid material library");
        std::vector<std::pair<const BYTE*,UINT>> images;
        for(UINT i=0;i<n;i++){auto bytes=b.u32();images.emplace_back(b.take(bytes),bytes);}
        std::vector<bool> linear(n,false);linear[1]=true;if(original)linear[3]=true;
        auto buffer=[&](UINT size,UINT type){D3D11_BUFFER_DESC d{};d.ByteWidth=size;d.Usage=D3D11_USAGE_IMMUTABLE;d.BindFlags=type;
            D3D11_SUBRESOURCE_DATA init{};init.pSysMem=b.take(size);ComPtr<ID3D11Buffer> buf;
            require(device->CreateBuffer(&d,&init,&buf),"Skater geometry");return buf;};
        auto modelCount=original?3u:b.u32();
        if(!modelCount||modelCount>256)throw std::runtime_error("Invalid art library model count");
        models.resize(modelCount);
        for(auto& actor:models){
            memcpy(actor.bind.data(),b.take(sizeof(Bind)),sizeof(Bind));UINT count=b.u32();
            actor.skin=original?0:1;actor.eyes=original?3:resource==132?8:0;actor.brows=original?4:7;
            if(!count||count>256)throw std::runtime_error("Invalid model draw parts");
            for(UINT i=0;i<count;i++){Part part;UINT vertices=b.u32();part.count=b.u32();part.albedo=b.u32();part.detail=b.u32();part.kind=b.u32();
                if(!vertices||vertices>900000||part.count>5400000||part.albedo>=n||part.detail>=n)throw std::runtime_error("Invalid mesh");
                if((original||resource==132||resource==133)&&part.kind==actor.eyes&&part.count==2040*3&&actor.bind[2].y>.85f){
                    // Matched paired-eyeball topology in the source wardrobe. Recover the
                    // actual landmark after each child/adult refit, not a generic face box.
                    if(vertices*52ull>b.size)throw std::runtime_error("Truncated face geometry");
                    V lo{9,9,9},hi{-9,-9,-9};
                    for(UINT v=0;v<vertices;v++){V q;memcpy(&q,b.data+52*v,sizeof(q));if(q.x<=0)continue;
                        lo={std::min(lo.x,q.x),std::min(lo.y,q.y),std::min(lo.z,q.z)};
                        hi={std::max(hi.x,q.x),std::max(hi.y,q.y),std::max(hi.z,q.z)};}
                    actor.eye=(lo+hi)*.5f;
                }
                linear[part.detail]=true;part.vertices=buffer(vertices*52,D3D11_BIND_VERTEX_BUFFER);part.indices=buffer(part.count*4,D3D11_BIND_INDEX_BUFFER);
                actor.parts.push_back(std::move(part));}
        }
        if(b.size)throw std::runtime_error("Art pack has trailing data");
        for(UINT i=0;i<n;i++)maps.push_back(texture(images[i].first,images[i].second,!linear[i],original&&i==3));
    }
    void pack(){
        std::vector<Actor> models;loadLibrary(101,true,models,textures);
        std::move(models.begin(),models.end(),actors.begin());
    }
    void viewportAt(float x,float y,float ww,float hh){D3D11_VIEWPORT v{x,y,ww,hh,0,1};ctx->RSSetViewports(1,&v);}
    void bindTarget(Target& rt,int ww,int hh){
        ID3D11ShaderResourceView* none[5]{};ctx->PSSetShaderResources(0,5,none);
        ctx->OMSetRenderTargets(1,rt.color.GetAddressOf(),rt.depth.Get());
        float clear[4]{};ctx->ClearRenderTargetView(rt.color.Get(),clear);
        if(rt.depth)ctx->ClearDepthStencilView(rt.depth.Get(),D3D11_CLEAR_DEPTH,1,0);
        viewportAt(0,0,float(ww),float(hh));
    }
    void upload(){
        D3D11_MAPPED_SUBRESOURCE m{};require(ctx->Map(constants.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&m),"Upload current pose");
        memcpy(m.pData,&params,sizeof(params));ctx->Unmap(constants.Get(),0);
    }
    void figurePass(int mode){
        ctx->IASetInputLayout(layout.Get());ctx->VSSetShader(meshVS.Get(),nullptr,0);ctx->PSSetShader(meshPS.Get(),nullptr,0);
        ctx->OMSetDepthStencilState(mode==2?depthOff.Get():depthOn.Get(),0);
    }
    void figure(const Actor& actor,const std::vector<ComPtr<ID3D11ShaderResourceView>>& maps,const Pose& p,int a,int mode,float scale=1,float opacity=1,unsigned member=0){
            params.place[0]=p.world.x;params.place[1]=p.world.y;params.place[2]=p.world.z;params.place[3]=p.yaw;
            bool human=actingTime>=0&&actor.eye.x>.01f;
            Acting act{};if(human){act=faceAct(actingTime,actingSeed+uint32_t(a)*92821u+member*51679u);
                params.face[0]=act.blink;params.face[1]=act.smile;params.face[2]=act.brow;
                params.eye[0]=actor.eye.x;params.eye[1]=actor.eye.y;params.eye[2]=actor.eye.z;params.eye[3]=1/actor.eye.x;}
            for(int k=0;k<17;k++){auto f=p.bones[k];
                if(human&&k==2){V neck=actor.bind[2]+V{0,-.04f,0};f=attach(neck,f(neck),f.r*ry(act.yaw)*rx(act.pitch));}
                float m[3][4]={{f.r.x.x,f.r.y.x,f.r.z.x,f.offset.x},{f.r.x.y,f.r.y.y,f.r.z.y,f.offset.y},{f.r.x.z,f.r.y.z,f.r.z.z,f.offset.z}};
                if(scale!=1)for(auto& row:m)for(float& value:row)value*=scale;
                memcpy(params.joint+k*3,m,sizeof(m));}
            params.pass[1]=float(a);params.pass[2]=float(mode);params.pass[3]=opacity;
            for(auto& part:actor.parts){params.pass[0]=float(part.kind);
                params.face[3]=!human?0.f:part.kind==actor.skin?1.f:part.kind==actor.eyes?2.f:part.kind==actor.brows&&part.count==192*3?3.f:0.f;
                upload();UINT stride=52,offset=0;
                ctx->IASetVertexBuffers(0,1,part.vertices.GetAddressOf(),&stride,&offset);ctx->IASetIndexBuffer(part.indices.Get(),DXGI_FORMAT_R32_UINT,0);
                ID3D11ShaderResourceView* mat[]{maps[part.albedo].Get(),maps[part.detail].Get()};ctx->PSSetShaderResources(0,2,mat);ctx->DrawIndexed(part.count,0,0);}
    }
    void figures(const std::array<Pose,3>& poses,int mode){
        figurePass(mode);
        for(int a=0;a<3;a++)figure(actors[a],textures,poses[a],a,mode);
    }
    void quad(ID3D11PixelShader* ps){
        ctx->OMSetDepthStencilState(depthOff.Get(),0);ctx->IASetInputLayout(nullptr);ctx->VSSetShader(screenVS.Get(),nullptr,0);ctx->PSSetShader(ps,nullptr,0);ctx->Draw(3,0);
    }
    void frame(double t,uint32_t seed){
        std::array<Pose,3> poses;for(int i=0;i<3;i++)poses[i]=skate(actors[i].bind,i,t,seed);
        for(int i=0;i<3;i++)for(int k=0;k<2;k++){
            auto& p=poses[i];auto sole=p.world+ry(p.yaw)(p.soles[k]);auto q=params.contacts[2*i+k];
            q[0]=sole.x;q[1]=sole.y;q[2]=sole.z;q[3]=p.yaw;
        }
        bindTarget(reflection,w/2,h/2);figures(poses,1);
        bindTarget(shade,w/2,h/2);figures(poses,2);
        bindTarget(scene,w,h);figures(poses,0);
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
        if(samples>1)ctx->ResolveSubresource(people.tex.Get(),0,scene.tex.Get(),0,DXGI_FORMAT_R8G8B8A8_UNORM_SRGB);
        else ctx->CopyResource(people.tex.Get(),scene.tex.Get());
        bindTarget(final,w,h);ID3D11ShaderResourceView* composite[]{textures[2].Get(),textures[3].Get(),reflection.srv.Get(),shade.srv.Get(),people.srv.Get()};
        ctx->PSSetShaderResources(0,5,composite);quad(icePS.Get());ctx->OMSetRenderTargets(0,nullptr,nullptr);
    }
#ifndef WP_METAL
    void show(int ww,int hh){
        if(ww<=0||hh<=0)return;
        if(ww!=clientW||hh!=clientH){ctx->OMSetRenderTargets(0,nullptr,nullptr);windowRT.Reset();
            require(swap->ResizeBuffers(0,ww,hh,DXGI_FORMAT_UNKNOWN,0),"Resize display");ComPtr<ID3D11Texture2D> back;
            require(swap->GetBuffer(0,IID_PPV_ARGS(&back)),"Display buffer");D3D11_RENDER_TARGET_VIEW_DESC v{};
            v.Format=DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;v.ViewDimension=D3D11_RTV_DIMENSION_TEXTURE2D;
            require(device->CreateRenderTargetView(back.Get(),&v,&windowRT),"Display view");clientW=ww;clientH=hh;}
        float size=std::min(ww/1280.f,hh/(garage?800.f:600.f));float width=1280*size,height=600*size;
        float x=(ww-width)*.5f,y=(hh-(garage?800:600)*size)*.5f+(garage?200*size:0);
        float black[4]{};ctx->OMSetRenderTargets(1,windowRT.GetAddressOf(),nullptr);ctx->ClearRenderTargetView(windowRT.Get(),black);
        viewportAt(x,y,width,height);ctx->PSSetShaderResources(0,1,final.srv.GetAddressOf());quad(copyPS.Get());
        ID3D11ShaderResourceView* none=nullptr;ctx->PSSetShaderResources(0,1,&none);
        auto status=swap->Present(1,0);require(status,"Present rink frame");
        if(status==DXGI_STATUS_OCCLUDED)Sleep(100);
    }
    void bmp(const std::filesystem::path& path){
        D3D11_TEXTURE2D_DESC d{};final.tex->GetDesc(&d);d.BindFlags=0;d.Usage=D3D11_USAGE_STAGING;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        ComPtr<ID3D11Texture2D> buffer;require(device->CreateTexture2D(&d,nullptr,&buffer),"Readback allocation");ctx->CopyResource(buffer.Get(),final.tex.Get());
        D3D11_MAPPED_SUBRESOURCE m{};require(ctx->Map(buffer.Get(),0,D3D11_MAP_READ,0,&m),"Read back rendered frame");
        std::ofstream out(path,std::ios::binary);auto put=[&](unsigned x,int n){for(int i=0;i<n;i++)out.put(char(x>>(8*i)));};
        out.write("BM",2);put(54+4*w*h,4);put(0,4);put(54,4);put(40,4);put(w,4);put(h,4);put(1,2);put(32,2);put(0,4);put(4*w*h,4);for(int i=0;i<4;i++)put(0,4);
        std::vector<BYTE> row(size_t(w)*4);
        for(int y=h-1;y>=0;y--){auto s=static_cast<const BYTE*>(m.pData)+y*m.RowPitch;
            for(int x=0;x<w;x++){row[x*4]=s[x*4+2];row[x*4+1]=s[x*4+1];row[x*4+2]=s[x*4];row[x*4+3]=255;}
            out.write(reinterpret_cast<char*>(row.data()),row.size());}
        ctx->Unmap(buffer.Get(),0);out.close();if(!out)throw std::runtime_error("Frame export failed");
    }
#endif
};
}
