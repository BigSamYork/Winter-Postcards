#ifndef WINTER_SLED_HILL_SNOW
#define WINTER_SLED_HILL_SNOW
#include "../Tracks/snowball.hlsli"
cbuffer SledHillSnow : register(b4){
    float4 hillLens;
    uint4 hillCells[128];
    float4 hillMarks[256];
};
float3 applyHillSnow(float3 photo,float2 uv,float4 guide){
    if(hillLens.w<.5||guide.g<.96||guide.b>0||guide.r>.01)return photo;
    float2 px=uv*float2(1280,600);
    int2 cell=clamp(int2(px/float2(80,75)),0,int2(15,7));
    uint4 bits=hillCells[16*cell.y+cell.x];
    [branch]if(!any(bits))return photo;
    float row=max(1.,px.y-hillLens.y),depth=hillLens.x*hillLens.z/row;
    float2 world=float2((px.x-640)*depth/hillLens.x,-depth);
    float2 dx=float2(depth/hillLens.x,0),dy=-world/row;
    float2 best=0;
    [loop]while(any(bits)){
        uint index;
        if(bits.x){index=firstbitlow(bits.x);bits.x&=bits.x-1;}
        else if(bits.y){index=32+firstbitlow(bits.y);bits.y&=bits.y-1;}
        else if(bits.z){index=64+firstbitlow(bits.z);bits.z&=bits.z-1;}
        else{index=96+firstbitlow(bits.w);bits.w&=bits.w-1;}
        float4 at=hillMarks[2*index],shape=hillMarks[2*index+1];
        float2 p=kidLocal(world-at.xy,at.zw)/shape.y;
        float2 a=kidLocal(dx,at.zw)/shape.y,b=kidLocal(dy,at.zw)/shape.y;
        if(shape.w<.5){
            float w=max(.006,.48*(abs(a.x)+abs(b.x)));
            float far=max(.007,.48*(abs(a.y)+abs(b.y)));
            float end=1-smoothstep(0,far,abs(p.y)-shape.x/shape.y);
            float side=abs(p.x),bed=1-smoothstep(.25-w,.276+w,side);
            float groove=(side-.185)/(.025+w),lip=(side-.285)/(.022+w);
            float skeg=exp(-groove*groove)*.025/(.025+w);
            float rim=exp(-lip*lip)*.022/(.022+w);
            best=max(best,end*shape.z*float2(.33*bed+.62*skeg,rim*.68));
        }else{
            float3 cov=.28*float3(dot(float2(a.x,b.x),float2(a.x,b.x)),a.x*a.y+b.x*b.y,a.y*a.y+b.y*b.y);
            float heel=kidPad(p-float2(0,-.049),float2(.043,.047),cov);
            float toe=kidPad(p-float2(0,.026),float2(.048,.065),cov);
            float edge=kidPad(p,float2(.058,.107),cov);
            float sink=max(toe,heel);
            best=max(best,shape.z*float2(sink,.60*saturate(edge-sink)));
        }
    }
    return max(0.,photo*(1-best.x*float3(.36,.31,.25))+(photo+.04)*best.y*.17);
}
#endif
