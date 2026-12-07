#ifndef WINTER_YETI_SNOW_TRACKS
#define WINTER_YETI_SNOW_TRACKS
cbuffer YetiSnow : register(b2) {
    float4 yetiLens;     // guest focal, horizon, eye, visible stamp count
    uint4 yetiBins[64];  // two 64-bit tile masks per register (16 x 8 tiles)
    float4 yetiSoles[128];
};

float2 yetiSoleField(float2 p,float side) {
    // Locations of heel pad, ball and five asymmetric toe pads in walker bind metres,
    // relative to the grounded ankle. Big toe is on the inside of each foot.
    p.x*=side;
    float heel=length((p-float2(.009,-.026))/float2(.089,.106));
    float ball=length((p-float2(-.003,.126))/float2(.127,.111));
    float arch=length((p-float2(.029,.046))/float2(.066,.127));
    float r=min(ball,min(heel,arch));
    [unroll]for(int j=0;j<5;j++){
        float2 q=(p-float2((j-2)*.044,.252-.013*j))/float2(.029,.050-.003*j);
        r=min(r,length(q));
    }
    float packing=1-smoothstep(.58,1.07,r);
    float rim=.25*exp2(-((r-1.09)*(r-1.09))*27.);
    return float2(.040*(rim-packing),packing);
}
// Apply on the background before the actor/shadow composite; ground is real mask.g.
float3 applyYetiSnow(float3 photo,float2 uv,float ground){
    if(ground<=0 || yetiLens.w<.5)return photo;
    float2 px=uv*float2(1280,600);int2 cell=clamp(int2(px/float2(80,75)),0,int2(15,7));
    int tile=cell.y*16+cell.x;uint4 pair=yetiBins[tile>>1];
    uint2 bits=(tile&1)?pair.zw:pair.xy;
    [branch]if(!any(bits))return photo;
    float depth=yetiLens.x*yetiLens.z/max(1.,px.y-yetiLens.y);
    float2 w=float2((px.x-640)*depth/yetiLens.x,-depth),best=0;
    [loop]while(any(bits)){
        uint high=bits.x?0u:1u;
        uint word=high?bits.y:bits.x,idx=32*high+firstbitlow(word);
        if(high)bits.y&=bits.y-1u;else bits.x&=bits.x-1u;
        float4 at=yetiSoles[2*idx],props=yetiSoles[2*idx+1];float2 d=(w-at.xy)*props.x;
        float2 p=float2(at.z*d.x-at.w*d.y,at.w*d.x+at.z*d.y);
        if(abs(p.x)>.17||p.y<-.16||p.y>.36)continue;
        float2 field=yetiSoleField(p,props.y);
        // Directional derivative toward the same upper-left key as the snow photo.
        float2 light=float2(-.72*at.z-.48*at.w,-.72*at.w+.48*at.z);
        float slope=(yetiSoleField(p-.014*light,props.y).x-yetiSoleField(p+.014*light,props.y).x)/.028;
        float2 r=float2(clamp(slope,-1.,1.)*props.z,field.y*props.w);
        if(abs(r.x)+r.y>abs(best.x)+best.y)best=r;
    }
    float3 change=photo*(min(0.,best.x)*float3(.40,.36,.31)-best.y*float3(.23,.19,.15))
                 +(photo+float3(.16,.15,.14))*max(0.,best.x)*float3(.44,.41,.36);
    return max(0.,photo+ground*change);
}
#endif
