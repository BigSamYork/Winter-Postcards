#pragma once
#import <Metal/Metal.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <map>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace wpmac {
struct Host { id<MTLDevice> device; NSURL *resources; };
NSData *resourceData(NSURL *root, int number);

// These lightweight handles let the shared show keep its mesh/material ownership
// and draw ordering. No COM or Windows implementation is compiled on macOS.
struct Object {
    unsigned refs=1;
    virtual ~Object()=default;
};
template<class T> class Handle {
    T *p=nullptr;
    static void retain(T *v){if(v)++v->refs;}
    static void release(T *v){if(v&&!--v->refs)delete v;}
public:
    Handle()=default;
    explicit Handle(T *v):p(v){retain(p);}
    Handle(const Handle& r):Handle(r.p){}
    Handle(Handle&& r) noexcept:p(std::exchange(r.p,nullptr)){}
    Handle& operator=(Handle r) noexcept {std::swap(p,r.p);return *this;}
    ~Handle(){release(p);}
    void Attach(T *v){release(p);p=v;}
    T* Get()const{return p;}
    T* operator->()const{return p;}
    explicit operator bool()const{return p!=nullptr;}
    T** operator&(){Attach(nullptr);return &p;}
    T* const* GetAddressOf()const{return &p;}
};
}
namespace Microsoft::WRL {template<class T> using ComPtr=wpmac::Handle<T>;}
using BYTE=uint8_t;
using UINT=unsigned;
using HWND=void*;
using WPARAM=uintptr_t;
using HRESULT=int;
inline constexpr bool FAILED(HRESULT hr){return hr<0;}
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
enum : unsigned { VK_NEXT=0x22,VK_RIGHT=0x27,VK_SPACE=0x20,VK_NUMPAD0=0x60,VK_NUMPAD9=0x69 };
enum : unsigned {
    D3D11_BIND_VERTEX_BUFFER=1,D3D11_BIND_INDEX_BUFFER=2,D3D11_BIND_CONSTANT_BUFFER=4,
    D3D11_BIND_RENDER_TARGET=8,D3D11_BIND_SHADER_RESOURCE=16,D3D11_BIND_DEPTH_STENCIL=32
};
enum : unsigned {
    D3D11_USAGE_IMMUTABLE=1,D3D11_USAGE_DYNAMIC,D3D11_CPU_ACCESS_WRITE,
    D3D11_MAP_WRITE_DISCARD,D3D11_RESOURCE_MISC_GENERATE_MIPS,D3D11_CLEAR_DEPTH,
    D3D11_COMPARISON_LESS_EQUAL,D3D11_BLEND_SRC_ALPHA,D3D11_BLEND_INV_SRC_ALPHA,
    D3D11_BLEND_ONE,D3D11_BLEND_OP_ADD,D3D11_COLOR_WRITE_ENABLE_ALL
};
enum : unsigned {D3D11_DEPTH_WRITE_MASK_ZERO=0,D3D11_DEPTH_WRITE_MASK_ALL=1};
enum : unsigned {
    DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,DXGI_FORMAT_R8G8B8A8_UNORM,DXGI_FORMAT_R16G16B16A16_UINT,
    DXGI_FORMAT_D24_UNORM_S8_UINT,DXGI_FORMAT_R32_UINT
};
struct D3D11_TEXTURE2D_DESC {
    UINT Width,Height,MipLevels,ArraySize,Format,BindFlags,Usage,MiscFlags;
    struct {UINT Count;} SampleDesc;
};
struct D3D11_SUBRESOURCE_DATA {const void *pSysMem;UINT SysMemPitch,SysMemSlicePitch;};
struct D3D11_BUFFER_DESC {UINT ByteWidth,Usage,BindFlags,CPUAccessFlags;};
struct D3D11_MAPPED_SUBRESOURCE {void *pData;};
struct D3D11_DEPTH_STENCIL_DESC {UINT DepthEnable,DepthWriteMask,DepthFunc;};
struct D3D11_BLEND_DESC {
    struct {UINT BlendEnable,SrcBlend,DestBlend,BlendOp,BlendOpAlpha,SrcBlendAlpha,DestBlendAlpha,RenderTargetWriteMask;} RenderTarget[1];
};
struct D3D11_VIEWPORT {float TopLeftX,TopLeftY,Width,Height,MinDepth,MaxDepth;};
struct ID3D11Buffer:wpmac::Object {
    id<MTLBuffer> data=nil;
    NSUInteger offset=0,length=0;
};
struct ID3D11Texture2D:wpmac::Object {
    id<MTLTexture> tex=nil,resolve=nil;
};
using ID3D11ShaderResourceView=ID3D11Texture2D;
using ID3D11RenderTargetView=ID3D11Texture2D;
using ID3D11DepthStencilView=ID3D11Texture2D;
struct ID3D11VertexShader:wpmac::Object {id<MTLFunction> fn=nil;int number=0;};
using ID3D11PixelShader=ID3D11VertexShader;
using ID3D11InputLayout=wpmac::Object;
using ID3D11SamplerState=wpmac::Object;
using ID3D11RasterizerState=wpmac::Object;
using ID3D11BlendState=wpmac::Object;
struct ID3D11DepthStencilState:wpmac::Object {id<MTLDepthStencilState> state=nil;};

struct ID3D11Device:wpmac::Object {
    id<MTLDevice> metal;
    NSURL *root;
    id<MTLCommandQueue> queue;
    id<MTLSamplerState> sampler;
    MTLVertexDescriptor *layout;
    id<MTLBuffer> zeros;
    id<MTLTexture> blank;
    using Key=std::tuple<int,int,NSUInteger,NSUInteger,NSUInteger,bool>;
    std::map<Key,id<MTLRenderPipelineState>> pipelines;

    explicit ID3D11Device(wpmac::Host);
    void loadShader(int number,bool vertex,ID3D11VertexShader**);
    HRESULT CreateBuffer(const D3D11_BUFFER_DESC*,const D3D11_SUBRESOURCE_DATA*,ID3D11Buffer**);
    HRESULT CreateTexture2D(const D3D11_TEXTURE2D_DESC*,const D3D11_SUBRESOURCE_DATA*,ID3D11Texture2D**);
    static HRESULT view(ID3D11Texture2D* tex,const void*,ID3D11Texture2D** out){++tex->refs;*out=tex;return 0;}
    static constexpr auto CreateDepthStencilView=&view,CreateRenderTargetView=&view,CreateShaderResourceView=&view;
    HRESULT CreateDepthStencilState(const D3D11_DEPTH_STENCIL_DESC*,ID3D11DepthStencilState**);
    HRESULT CreateBlendState(const D3D11_BLEND_DESC*,ID3D11BlendState** out){*out=new ID3D11BlendState;return 0;}
    id<MTLRenderPipelineState> pipeline(ID3D11VertexShader*,ID3D11PixelShader*,id<MTLTexture>,id<MTLTexture>,bool);
    void upload(id<MTLTexture>,const D3D11_SUBRESOURCE_DATA*);
    void mips(id<MTLTexture>);
    void flushUploads();
private:
    id<MTLCommandBuffer> transfer=nil;
    id<MTLBlitCommandEncoder> blit=nil;
    NSUInteger pendingBytes=0;
    void beginUpload(NSUInteger bytes);
};

struct ID3D11DeviceContext:wpmac::Object {
    explicit ID3D11DeviceContext(ID3D11Device* d):dev(d){}
    void begin();
    void finish();
    void cancel();
    void OMSetRenderTargets(UINT,ID3D11RenderTargetView* const*,ID3D11DepthStencilView*);
    void ClearRenderTargetView(ID3D11RenderTargetView*,const float*);
    void ClearDepthStencilView(ID3D11DepthStencilView*,UINT,float,uint8_t){}
    void RSSetViewports(UINT,const D3D11_VIEWPORT*);
    void IASetInputLayout(ID3D11InputLayout*){} // Layout is baked into the Metal PSO.
    void IASetVertexBuffers(UINT,UINT,ID3D11Buffer* const* v,const UINT*,const UINT*){vertices=*v;}
    void IASetIndexBuffer(ID3D11Buffer* b,UINT,UINT){indices=b;}
    void VSSetShader(ID3D11VertexShader* s,const void*,UINT){vs=s;}
    void PSSetShader(ID3D11PixelShader* s,const void*,UINT){ps=s;}
    void PSSetShaderResources(UINT,UINT,ID3D11ShaderResourceView* const*);
    void VSSetConstantBuffers(UINT,UINT,ID3D11Buffer* const*);
    void PSSetConstantBuffers(UINT,UINT,ID3D11Buffer* const*);
    void OMSetDepthStencilState(ID3D11DepthStencilState* d,UINT){depthState=d->state;}
    void OMSetBlendState(ID3D11BlendState* b,const void*,UINT){alphaBlend=b!=nullptr;}
    HRESULT Map(ID3D11Buffer*,UINT,UINT,UINT,D3D11_MAPPED_SUBRESOURCE*);
    void Unmap(ID3D11Buffer*,UINT){}
    void UpdateSubresource(ID3D11Texture2D* t,UINT,const void*,const void* src,UINT row,UINT){
        D3D11_SUBRESOURCE_DATA data{src,row,0};dev->upload(t->tex,&data);
    }
    void GenerateMips(ID3D11ShaderResourceView* t){dev->mips(t->tex);}
    void ResolveSubresource(ID3D11Texture2D*,UINT,ID3D11Texture2D*,UINT,UINT);
    void CopyResource(ID3D11Texture2D*,ID3D11Texture2D*);
    void DrawIndexed(UINT,UINT,int);
    void Draw(UINT,UINT);
private:
    ID3D11Device *dev;
    id<MTLCommandBuffer> command=nil;
    id<MTLRenderCommandEncoder> encoder=nil;
    id<MTLTexture> color=nil,depth=nil,resolve=nil;
    id<MTLDepthStencilState> depthState=nil,boundDepth=nil;
    id<MTLRenderPipelineState> boundPipeline=nil;
    ID3D11VertexShader *vs=nullptr,*ps=nullptr;
    ID3D11Buffer *vertices=nullptr,*indices=nullptr;
    std::array<ID3D11Buffer*,5> vConstants{},pConstants{};
    std::array<id<MTLTexture>,16> textures{};
    std::array<id<MTLBuffer>,5> vBound{},pBound{};
    std::array<NSUInteger,5> vOffset{},pOffset{};
    NSUInteger dirt=0xffff,slab=0,cursor=0;
    std::vector<id<MTLBuffer>> arena;
    bool alphaBlend=false;
    MTLClearColor clear{};
    MTLViewport viewport{};
    void startPass();
    void endPass();
    void prepare();
};
