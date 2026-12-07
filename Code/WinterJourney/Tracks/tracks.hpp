#pragma once
#ifdef WP_METAL
#include "../../../macos/engine/MetalCommands.hpp"
#else
#include <d3d11.h>
#include <wrl/client.h>
#endif
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>
#include "layout.h"

namespace winter::snow_tracks {
struct Texel { uint16_t enter, leave, slope, packing; };
static_assert(sizeof(Texel)==8);

struct Maps {
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> cutter, sled;

    // Raw RCDATA / file contents, not a path. Upload once, never update per frame.
    void load(ID3D11Device* dev, const void* data, size_t bytes) {
        const auto* p=static_cast<const uint8_t*>(data);
        auto take=[&](size_t n) {
            if(n>bytes) throw std::runtime_error("Truncated snow track asset");
            auto* r=p; p+=n; bytes-=n; return r;
        };
        if(!p || std::memcmp(take(8),"SNOWTR02",8)) throw std::runtime_error("Wrong snow track asset");
        auto count=[&](){uint16_t n;std::memcpy(&n,take(2),2);return n;};
        auto make=[&](UINT rows,UINT slices) {
            std::vector<Texel> pixels(size_t(SNOW_W)*rows*slices);
            std::vector<D3D11_SUBRESOURCE_DATA> sub(slices);
            for(UINT k=0;k<slices;++k){
                auto* first=pixels.data()+k*rows*SNOW_W;
                sub[k]={first,SNOW_W*sizeof(Texel),0};
                for(UINT y=0;y<rows;++y){
                    unsigned end=0;
                    for(unsigned spans=count();spans;--spans){
                        unsigned x=count(),n=count();
                        if(!n || x<end || x+n>SNOW_W)throw std::runtime_error("Invalid snow track run");
                        std::memcpy(first+y*SNOW_W+x,take(n*sizeof(Texel)),n*sizeof(Texel));end=x+n;
                    }
                }
            }
            D3D11_TEXTURE2D_DESC d{};d.Width=SNOW_W;d.Height=rows;d.ArraySize=slices;d.MipLevels=1;
            d.Format=DXGI_FORMAT_R16G16B16A16_UINT;d.SampleDesc.Count=1;d.Usage=D3D11_USAGE_IMMUTABLE;
            d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
            Microsoft::WRL::ComPtr<ID3D11Texture2D> tex;
            Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv;
            if(FAILED(dev->CreateTexture2D(&d,sub.data(),&tex)) ||
               FAILED(dev->CreateShaderResourceView(tex.Get(),nullptr,&srv)))throw std::runtime_error("Upload snow tracks");
            return srv;
        };
        auto c=make(CUTTER_H,3),s=make(SLED_H,1);
        if(bytes) throw std::runtime_error("Trailing snow track asset data");
        cutter=std::move(c);sled=std::move(s);
    }
    void bind(ID3D11DeviceContext* ctx) const {
        ID3D11ShaderResourceView* views[]={cutter.Get(),sled.Get()};ctx->PSSetShaderResources(7,2,views);
    }
};
}
