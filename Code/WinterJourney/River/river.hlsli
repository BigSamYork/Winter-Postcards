#ifndef WINTER_CANYON_RIVER
#define WINTER_CANYON_RIVER
Texture2D canyonRiverField : register(t12); // RGBA8 UNORM, not sRGB

bool canyonRiverPlate(float plate) {
    return (plate >= 5. && plate <= 9.) || plate == 15.;
}

float3 canyonWave(float2 q) {
    // Opposite edges are padded with one periodic texel. No Wrap sampler or mips.
    return canyonRiverField.SampleLevel(linearClamp,
        (float2(769.,401.)+frac(q/256.)*256.)/float2(1344.,672.),0).rgb*2.-1.;
}

float3 canyonWetPixel(float3 base, float2 uv, float2 p, float2 scale, float3 mat,
                      float clearance, float2 dx, float2 dy, float t) {
    const float2 size=float2(1280.,600.);
    float footprint=max(1.,max(length(dx*size),length(dy*size)));
    // Material coordinates follow the upstream leftward turn and the widening
    // downstream branch. Scrolling in this space, not in image UV, accelerates
    // the near current without the time-growing shear of velocity(x)*time.
    float z=max(80.,p.y-95.);
    float turn=max(241.-p.y,0.);
    float centre=160.+4.48*(p.y-238.)+.128*turn*turn;
    float side=(p.x-centre)/z;
    float2 plane=float2(side*175.+(mat.g*255.-128.)*(34./255.),225.*log(z/170.));
    float3 broad=canyonWave(plane*float2(.79,.71)-t*float2(.58,3.18));
    float2 finely=plane*float2(1.23,1.17)+float2(.095*plane.y,-.041*plane.x);
    float3 shortWave=canyonWave(finely+float2(101,43)+broad.rg*2.7-t*float2(-.72,5.1));
    float fine=smoothstep(55.,112.,z*scale.y/footprint);
    float slope=.70*broad.r+.39*fine*shortWave.g;
    float2 flow=float2(clamp(4.48-.256*turn+side,-6.,6.),1.)*(z/225.)*4.8*scale;

    // Two overlapping transport intervals; the returning sample is fully dark
    // at its reset. Keep bilinear donors inside the traced channel, even beside a rock.
    float f=frac(t*.52+dot(plane,float2(.0024,.0017)));
    float g=frac(f+.5);
    float w=abs(2.*f-1.);
    w=w*w*(3.-2.*w);
    float2 bend=float2(broad.g*2.0,slope*2.8)*(z/210.)*scale;
    float2 u=(.5-f)*flow*1.92+bend, v=(.5-g)*flow*1.92+bend;
    float room=max(0.,clearance-.85*footprint);
    u*=min(1.,room*rsqrt(max(.00001,dot(u,u))));
    v*=min(1.,room*rsqrt(max(.00001,dot(v,v))));
    float3 advected=lerp(tex.SampleGrad(linearClamp,uv+u/size,dx,dy).rgb,
                         tex.SampleGrad(linearClamp,uv+v/size,dx,dy).rgb,w);

    // Ripple normals break up the existing silver, amber and blue reflection;
    // the light comes from the print. No foam pigment or animated white lines.
    float energy=slope*(.27+.17*mat.b)+.07*broad.b+.054*fine*shortWave.r;
    return lerp(base,advected*exp2(energy),smoothstep(.10,3.7,clearance));
}

float3 canyonRiverPhoto(float3 base, float2 uv, float plate, float t) {
    float3 result=base;
    // Derivatives of the unperturbed print, before any per-pixel branches.
    float2 dx=ddx(uv), dy=ddy(uv);
    [branch] if(plate!=5. && canyonRiverPlate(plate)) {
        // Pixel-centre registration for the shared cropped print; 15 has its own matte.
        float2 pixel=uv*float2(1280,600)-.5;
        bool wide=(plate==15.);
        float2 scale=(plate==8.)?float2(1,1):wide?float2(.43,.405):float2(.562445,.562765);
        float2 offset=(plate==8.)?float2(0,0):wide?float2(532,312):
                      float2(544.88,plate==6.?174.731:plate==7.?382.14:234.479);
        float2 p=(pixel-offset)/scale;
        float2 field=wide?pixel+float2(-544,32):p-float2(0,160);
        bool inside=wide ? all(field>=float2(0,400)) && all(field<=float2(735,599)):
                           all(field>=0.) && all(field<=float2(1343,399));
        [branch] if(inside) {
            float3 mat=canyonRiverField.SampleLevel(linearClamp,(field+.5)/float2(1344,672),0).rgb;
            [branch] if(mat.r>0.)
                result=canyonWetPixel(base,uv,p,scale,mat,mat.r*48.*(wide?1.:min(scale.x,scale.y)),dx,dy,t);
        }
    }
    return result;
}
float3 superiorLake(float3 base,float2 uv,float room,float t){
    float2 dx=ddx(uv),dy=ddy(uv);
    float3 result=base;
    [branch]if(room>.02){
        float2 p=uv*float2(1280.,600.);
        float depth=max(0.,p.y-359.),perspective=smoothstep(1.,214.,depth);
        float2 plane=float2((p.x-640.)*105./(85.+depth),145.*log(1.+depth/62.));
        float3 swell=canyonWave(plane*float2(.42,.91)+t*float2(-2.2,3.8));
        float3 capillary=canyonWave(plane*float2(.92,2.1)+swell.rg*2.7+t*float2(3.6,6.1));
        float2 slope=swell.rg*.76+capillary.gr*.31;
        float2 bend=slope*float2(12.,4.5)*(.17+.83*perspective);
        bend*=min(1.,max(0.,room*32.-1.4)*rsqrt(max(.00001,dot(bend,bend))));
        float3 reflected=tex.SampleGrad(linearClamp,uv+bend/float2(1280.,600.),dx,dy).rgb;
        float sheen=(.45*swell.b+.55*capillary.r)*(.06+.31*perspective);
        result=lerp(base,reflected*exp2(sheen)+float3(.002,.003,.004)*max(0.,sheen),
                    smoothstep(.02,.17,room)*smoothstep(0.,6.,depth));
    }
    return result;
}
#endif
