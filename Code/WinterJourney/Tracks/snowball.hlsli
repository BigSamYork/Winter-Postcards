#ifndef WINTER_SNOWBALL_TRACKS
#define WINTER_SNOWBALL_TRACKS
cbuffer SnowballBoots : register(b3){
    float4 kidLens;      // focal length, horizon, eye, live strike count
    uint4 kidCells[64];
    float4 kidSoles[128];
};
float2 kidLocal(float2 d,float2 cs){return float2(dot(d,float2(cs.x,-cs.y)),dot(d,cs.yx));}
// Pixel-filtered elliptical pads. Retain area rather than inflating tiny
// Lantern Court boots to an arbitrary minimum size in image space.
float kidPad(float2 p,float2 r,float3 filterCov){
    float3 c=filterCov+float3(r.x*r.x,0,r.y*r.y);
    float det=max(1e-12,c.x*c.z-c.y*c.y);
    float e=(c.z*p.x*p.x-2*c.y*p.x*p.y+c.x*p.y*p.y)/det;
    return (1-smoothstep(.33,1.14,e))*saturate(r.x*r.y*rsqrt(det));
}
float3 applySnowballSnow(float3 photo,float2 uv,float4 guide){
    if(kidLens.w<.5||guide.g<.96||guide.b>0||guide.r>.01)return photo;
    float2 px=uv*float2(1280,600);
    int2 cell=clamp(int2(px/float2(80,75)),0,int2(15,7));int tile=16*cell.y+cell.x;
    uint4 pair=kidCells[tile>>1];uint2 bits=(tile&1)?pair.zw:pair.xy;
    [branch]if(!any(bits))return photo;
    float row=max(1.,px.y-kidLens.y),depth=kidLens.x*kidLens.z/row;
    float2 world=float2((px.x-640)*depth/kidLens.x,-depth);
    float2 dx=float2(depth/kidLens.x,0),dy=-world/row;
    float2 best=0;
    [loop]while(any(bits)){
        uint high=bits.x?0u:1u,word=high?bits.y:bits.x,index=32*high+firstbitlow(word);
        if(high)bits.y&=bits.y-1u;else bits.x&=bits.x-1u;
        float4 at=kidSoles[2*index],info=kidSoles[2*index+1];
        float2 p=kidLocal(world-at.xy,at.zw)*info.x;
        float2 a=kidLocal(dx,at.zw)*info.x,b=kidLocal(dy,at.zw)*info.x;
        float3 cov=.28*float3(a.x*a.x+b.x*b.x,a.x*a.y+b.x*b.y,a.y*a.y+b.y*b.y);
        // Indexed vertices within 18 mm of snow: cross width .079/.076 m;
        // heel/toe relative to the rendered sole marker -.093..+.084 m.
        float width=lerp(.040,.038,info.y);
        float heel=kidPad(p-float2(.002*info.z,-.051),float2(width*.88,.041),cov);
        float toe=kidPad(p-float2(-.002*info.z,.024),float2(width,.060),cov);
        float pack=max(heel,toe)*info.w;
        float edge=kidPad(p-float2(.004*info.z,.001),float2(width+.010,.104),cov)*info.w;
        best=max(best,float2(pack,edge));
    }
    float rim=max(0.,best.y-best.x);
    return max(0.,photo*(1-best.x*float3(.36,.30,.24))+(photo+.06)*rim*.12);
}
#endif
