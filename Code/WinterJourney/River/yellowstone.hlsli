#ifndef WINTER_YELLOWSTONE
#define WINTER_YELLOWSTONE
float2 bendSegment(float y,float4 a,float2 slopes){
    float span=a.y-a.x,u=saturate((y-a.x)/span),u2=u*u;
    float x=lerp(a.z,a.w,u2*(3-2*u))+span*u*(1-u)*(slopes.x*(1-u)-slopes.y*u);
    float rate=6*u*(1-u)*(a.w-a.z)/span+(3*u2-4*u+1)*slopes.x+(3*u2-2*u)*slopes.y;
    return float2(x,rate);
}
float2 yellowBend(float y){
    if(y<410)return bendSegment(y,float4(376,410,609,633),float2(.7,.82));
    if(y<458)return bendSegment(y,float4(410,458,633,665),float2(.82,0));
    if(y<483)return bendSegment(y,float4(458,483,665,660),float2(0,-1.30));
    if(y<552)return bendSegment(y,float4(483,552,660,554),float2(-1.30,-.85));
    return bendSegment(y,float4(552,600,554,562),float2(-.85,.1));
}
float3 yellowstoneWater(float3 base,float2 uv,float wet,float t){
    const float2 dim=float2(1280,600);
    float3 result=base;
    float2 dx=ddx(uv),dy=ddy(uv);
    [branch]if(wet>0){
        float2 p=uv*dim-.5;
        float room=max(0.,32.*wet-max(1.,max(length(dx*dim),length(dy*dim))));
        float h=max(0.,p.y-217.),river=smoothstep(373.,398.,p.y);
        float plume=smoothstep(287.,350.,p.y)*(1.-smoothstep(373.,398.,p.y));
        float descent=sqrt(1.+h*.042)-1.;
        float2 bend=yellowBend(p.y);
        float scale=lerp(1.,.55,saturate((p.y-377.)/222.));
        // All layers travel an integer number of wrapped 256-texel tiles in
        // 32 seconds. Nothing rewinds or fades when the phase rolls over.
        float phase=frac(t/32.),travel=256.*phase;
        float3 sheet=canyonWave(float2(2.4*p.x+1.9*sin(.028*h),descent*111.-3.*travel));
        float3 threads=canyonWave(float2(4.7*p.x+2.6*sheet.g,descent*186.-5.*travel+79.));
        float2 bed=float2((p.x-bend.x)*scale,158.*log(1.+max(0.,p.y-375.)/126.));
        float3 swell=canyonWave(bed*float2(1.35,1.05)+float2(61.,-travel));
        float3 riffle=canyonWave(bed*float2(2.1,2.4)+2.4*swell.rg+float2(-93.,-2.*travel));
        float2 run=normalize(float2(bend.y,1.));
        float2 velocity=lerp(float2(.38*sheet.g,17.+45.*descent),run*(9.+.096*max(0.,p.y-375.)),river);
        float3 churn=canyonWave(float2((p.x-608.)*.91+6.*sin(6.2831853*phase),h*.80-travel)+sheet.rg);
        velocity=lerp(velocity,float2((p.x-607.)*.18+churn.g*1.6,4.+4.8*churn.r),plume*.93);
        float2 refraction=lerp(float2(.90*sheet.g+threads.r*.48,2.*sheet.r),float2(swell.g*2.7,riffle.g*1.6),river);
        float offset=lerp(.14*sheet.g+.06*threads.r,.17*swell.g+.08*riffle.r,river);
        float2 shift=refraction+offset*velocity;
        shift*=min(1.,room*rsqrt(max(.0001,dot(shift,shift))));
        float3 src=tex.SampleGrad(linearClamp,uv+shift/dim,dx,dy).rgb;
        float energy=lerp(.30*sheet.r+.13*threads.g,.25*swell.r+.14*riffle.r,river);
        float foam=plume*saturate(.49+.38*churn.r+.20*sheet.g);
        float3 motion=src*exp2(energy*(1.-.55*plume))+float3(.031,.048,.057)*foam;
        result=lerp(base,motion,smoothstep(0.,2.8,room));
    }
    return result;
}
#endif
