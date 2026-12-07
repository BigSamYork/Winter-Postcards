#ifndef WJ_CANYON_FIRE
#define WJ_CANYON_FIRE
#include "fire_matte.hlsli"

float cfCoverAt(int2 cell) {
    uint idx = uint(cell.y*81+cell.x);
    return float((cfMatte[idx >> 2] >> (8*(idx & 3))) & 255u) / 255.;
}
float cfForeground(float2 p) {
    if(p.y<472.) return 0.;
    if(p.y>=540.) return 1.;
    float2 q=clamp((p-float2(660,472))*.5,0.,float2(79.999,34.999));
    int2 i=(int2)q; float2 f=frac(q);
    return lerp(lerp(cfCoverAt(i),cfCoverAt(i+int2(1,0)),f.x),
                lerp(cfCoverAt(i+int2(0,1)),cfCoverAt(i+1),f.x),f.y);
}
uint cfBits(int2 v) {
    uint h=uint(v.x)*0x9e3779b9u+uint(v.y)*0xc2b2ae35u;
    h ^= h>>16; h *= 0x7feb352du; h ^= h>>15;
    return h;
}
float cfNoise(float2 p) {
    int2 i=(int2)floor(p); float2 f=frac(p); f=f*f*(3.-2.*f);
    float4 n=float4(cfBits(i)&65535u,cfBits(i+int2(1,0))&65535u,
                    cfBits(i+int2(0,1))&65535u,cfBits(i+1)&65535u)/65535.;
    return lerp(lerp(n.x,n.y,f.x),lerp(n.z,n.w,f.x),f.y);
}

// One burning sheet. The base stays fixed on the fuel while folds travel
// upward. The narrow, high portions stretch, neck down and separate.
float cfSheet(float x,float h,float root,float width,float reach,float lean,
              float curl,float ripple,float fold,float eddy,float age) {
    float u=max(0.,h)/reach;
    float center=root+lean*u*u+curl*(.9+8.5*u)+ripple*(1.2+3.8*u)
                 +sin(age+u*8.3)*u*2.8;
    float spread=width*(1.-.98*u)+width*.12*sin(age*.63+u*4.8);
    float edge=spread-abs(x-center)+fold*(1.3+4.7*u);
    // Elongated, brighter billows linked by short cooling necks.
    edge += (eddy-.48)*lerp(1.,10.,saturate(u));
    return min(edge,(reach-h)*.40+(fold+.58*curl)*7.);
}

float3 cfBurn(float3 base,float2 p,float t,float3 sourceReference,float occlusion) {
    float x=p.x-740., h=530.-p.y;
    float flicker=.53*sin(7.17*t+.35*sin(1.37*t))+.30*sin(10.83*t+1.3)+.17*sin(16.7*t);
    float lobe=.55*sin(3.21*t+x*.023)+.45*sin(5.86*t-x*.043);
    float2 pool=float2((x-2.)/116.,(h-5.)/44.);
    float spill=saturate(1.-dot(pool,pool)); spill*=spill;
    float3 outRGB=sourceReference + spill*(.65*flicker+.35*lobe)*
        (max(sourceReference,0.)*float3(.30,.20,.07)+float3(.029,.008,.0014));
    [branch] if(abs(x)<75. && h>=-10.) {
        float foreground=cfForeground(p);
        float fuel=smoothstep(-9.,4.,h)*(1.-smoothstep(49.,64.,abs(x)));
        [branch] if(h<141. && foreground<.999 && fuel>.0001) {
            float stream=h-45.*t;
            float curl=2.*cfNoise(float2(x*.019+4.8,stream*.033))-1.;
            float wave=2.*cfNoise(float2(x*.052-curl*.41,stream*.061+t*.44))-1.;
            float fine=2.*cfNoise(float2(x*.227+wave*.73,stream*.128))-1.;
            float fold=2.*cfNoise(float2(x*.12-wave*.8,stream*.108-t*.78))-1.+.34*fine;
            float eddy=cfNoise(float2(x*.092+curl*.63,stream*.078+wave*.45));
            float tip=sin(3.69*t)+.55*sin(6.42*t+1.4);
            float lean=1.8+4.2*sin(1.51*t)+3.4*sin(2.31*t);
            float d0=cfSheet(x,h,-2.,21.,103.+12.*tip,lean,curl,wave,fold,eddy,1.72*t);
            float d1=cfSheet(x,h,-23.,13.,68.+13.*sin(4.31*t+.6),-8.+lean*.60,
                             curl,wave,fold,eddy,1.86*t+1.1);
            float d2=cfSheet(x,h,20.,15.,77.+12.*sin(3.35*t+1.7),7.+lean*.66,
                             curl,wave,fold,eddy,2.11*t+2.6);
            float d3=cfSheet(x,h,-40.,9.,43.+8.*sin(4.83*t),-4.,
                             curl,wave,fold,eddy,2.21*t+4.3);
            float d4=cfSheet(x,h,38.,10.,46.+9.*sin(4.15*t+1.),4.,
                             curl,wave,fold,eddy,1.95*t+5.4);
            float d=max(max(max(d0,d1),max(d2,d3)),d4);
            float skin=smoothstep(-3.8,3.5,d)*fuel;
            // Small interfold gaps remain translucent, rather than clipping
            // to a filled yellow polygon. The heat changes with sheet depth.
            float foldLine=1.-smoothstep(.04,.34,abs(fold+.35*wave));
            float body=saturate(.17+d*.042+(1.-saturate(h/111.))*.43
                               +.118*wave+.12*fold+.15*foldLine);
            float3 ember=float3(.83,.112,.012);
            float3 flame=lerp(ember,float3(1.,.51,.059),smoothstep(.06,.55,body));
            flame=lerp(flame,float3(1.,.91,.53),smoothstep(.48,.97,body));
            flame=lerp(flame,float3(1.,.961,.76),smoothstep(.77,1.,body)*(.67+.25*eddy));
            float aura=exp2(-.094*abs(d))*smoothstep(-20.,-2.,d)*fuel;
            outRGB+=float3(.18,.039,.0034)*aura*(1.-foreground);
            outRGB=lerp(outRGB,flame,(1.-foreground)*skin);
        }
        // Two independently emitted flecks; births and deaths happen at zero
        // opacity. Their arcs do not blink synchronously or trace the same path.
        [unroll] for(int k=0;k<2;k++) {
            float cycle=t*(k==0?.56:.37)+k*.43;
            int birth=(int)floor(cycle);
            float age=frac(cycle);
            float r=float(cfBits(int2(birth,89+k))&65535u)/65535.;
            float s=float(cfBits(int2(birth,33+k))&65535u)/65535.;
            float2 pos=float2((r-.5)*25.+(s-.28)*30.*age+4.*sin(age*7.+r*7.)*age,
                              34.+age*(122.+11.*s)-21.*age*age);
            float2 e=(float2(x,h)-pos)/float2(.68,1.15+k*.22);
            outRGB+=float3(.96,.36,.039)*exp2(-dot(e,e))*smoothstep(.05,.25,age)*
                    (1.-smoothstep(.57,.89,age))*step(.31,r)*(1.-foreground);
        }
    }
    // Apply only the exposed background delta. Lerping the finished plate
    // toward flame would bleach a partially covered actor's antialiased edge.
    return max(base+(outRGB-sourceReference)*saturate(occlusion),0.);
}

float3 canyonFire(float3 base,float2 uv,float t,int plate,float3 sourceReference,float occlusion) {
    float3 color=base;
    [branch] if(plate==6 || plate==8 || plate==9 || plate==15) {
        float4 rig=plate==8?float4(346.91,577.38,1.7704,1.7616):
                   plate==9?float4(740.01,559.71,.9996,.9993):
                   plate==15?float4(677.76,537.83,.807,.704):float4(740,500,1,1);
        // Map pixel centres to the original 06 print, not to a screen-space bbox.
        float2 p=(uv*float2(1280,600)-.5-rig.xy)/rig.zw+float2(740,500);
        [branch] if(occlusion>0. && abs(p.x-740.)<=116. && p.y>=360. && p.y<=569.)
            color=cfBurn(base,p,t+plate*.413,sourceReference,occlusion);
    }
    return color;
}
#endif
