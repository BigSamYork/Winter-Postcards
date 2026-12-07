#pragma once
#include <zlib.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace wpmac {
// The verified 1.4.3 packs contain non-interlaced, 8-bit grayscale, RGB and
// RGBA PNGs. Preserve straight RGB (even at alpha zero) and raw mask channels;
// drawing CGImages into a color-managed premultiplied CGContext loses both.
inline std::vector<uint8_t> decodePNG(const uint8_t* src,unsigned length,unsigned& w,unsigned& h){
    auto invalid=[](){throw std::runtime_error("Invalid or unsupported PNG in postcard art");};
    auto big=[](const uint8_t* p){return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|uint32_t(p[3]);};
    if(length<33||std::memcmp(src,"\x89PNG\r\n\x1a\n",8)||big(src+8)!=13||std::memcmp(src+12,"IHDR",4))invalid();
    w=big(src+16);h=big(src+20);
    const unsigned channels=src[25]==0?1:src[25]==2?3:src[25]==6?4:0;
    if(!w||!h||w>4096||h>4096||!channels||src[24]!=8||src[26]||src[27]||src[28])invalid();
    std::vector<uint8_t> compressed;
    bool end=false;
    for(size_t p=33;p+12<=length;){
        const uint32_t size=big(src+p);if(size>length-p-12)invalid();
        const auto *type=src+p+4,*bytes=src+p+8;
        if(!std::memcmp(type,"IDAT",4))compressed.insert(compressed.end(),bytes,bytes+size);
        if(!std::memcmp(type,"tRNS",4))invalid();
        if(!std::memcmp(type,"IEND",4)){end=size==0&&p+12==length;break;}
        p+=12+size;
    }
    if(!end||compressed.empty())invalid();
    const size_t stride=size_t(w)*channels;
    std::vector<uint8_t> rows((stride+1)*h),out(size_t(w)*h*4);
    uLongf n=static_cast<uLongf>(rows.size());
    if(uncompress(rows.data(),&n,compressed.data(),static_cast<uLong>(compressed.size()))!=Z_OK||n!=rows.size())invalid();
    for(unsigned y=0;y<h;y++){
        auto* row=rows.data()+y*(stride+1)+1;
        auto* up=y?row-stride-1:nullptr;
        switch(row[-1]){
        case 0:break;
        case 1:for(size_t i=channels;i<stride;i++)row[i]+=row[i-channels];break;
        case 2:if(up)for(size_t i=0;i<stride;i++)row[i]+=up[i];break;
        case 3:for(size_t i=0;i<stride;i++)row[i]+=((i>=channels?row[i-channels]:0)+(up?up[i]:0))/2;break;
        case 4:for(size_t i=0;i<stride;i++){
            int a=i>=channels?row[i-channels]:0,b=up?up[i]:0,c=up&&i>=channels?up[i-channels]:0;
            int pa=std::abs(b-c),pb=std::abs(a-c),pc=std::abs(a+b-2*c);
            row[i]+=pa<=pb&&pa<=pc?a:pb<=pc?b:c;
        }break;
        default:invalid();
        }
        auto* dst=out.data()+size_t(y)*w*4;
        if(channels==4)std::memcpy(dst,row,stride);
        else for(unsigned x=0;x<w;x++){
            const auto* pixel=row+x*channels;
            dst[x*4]=pixel[0];dst[x*4+1]=channels==1?pixel[0]:pixel[1];
            dst[x*4+2]=channels==1?pixel[0]:pixel[2];dst[x*4+3]=255;
        }
    }
    return out;
}
}
