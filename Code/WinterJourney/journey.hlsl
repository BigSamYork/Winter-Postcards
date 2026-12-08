#include "../RibbonRink/rink.hlsl"
#include "Tracks/tracks.hlsli"
#include "Tracks/snowball.hlsli"
#include "SledHill/snow.hlsli"
#include "Fire/fire.hlsli"
#include "River/river.hlsli"
#include "River/yellowstone.hlsli"
#include "Street/street.hlsli"
#include "Wildlife/photo_trees.hlsli"
#include "NorthVillage/village31.hlsli"
cbuffer Stage : register(b1){
    float4 lens;       // focal length, horizon, eye, sky-only
    float4 keyLight;   // direction to the key, intensity
    float4 weather;    // continuous clock, snow strength, aurora strength, meteor phase
    float4 site;       // plate, local time, seed phase, crossfade
    float4 radiance;   // RGB key light, fill exposure
    float4 hearth;     // snow contact (active-picture pixels), print scale, phase
    float4 printInfo;  // visit-stable store sign tile
};
Texture2D hearthPhoto : register(t10);
Texture2D terrainMask : register(t11);
Texture2D townSign : register(t13);
#include "Superior/shore.hlsli"
float hash21(float2 p){
    float3 v=frac(float3(p.xyx)*float3(.1031,.1030,.0973));v+=dot(v,v.yzx+33.33);return frac((v.x+v.y)*v.z);
}
float4 projectStage(float3 p){float z=-p.z;return float4(p.x*(lens.x/640.),(p.y-lens.z)*(lens.x/300.)+(1-lens.y/300.)*z,z*1.00025-.07,z);}
Hit journeyVS(Vertex v){
    expression(v);
    Hit o;float3 p=0,n=0;
    [unroll]for(int k=0;k<4;k++){p+=transformed(v.p,1,v.bone[k])*v.weight[k];n+=transformed(v.n,0,v.bone[k])*v.weight[k];}
    o.world=yaw(p)+place.xyz;o.n=yaw(n);o.uv=v.uv;o.local=v.p;float3 q=o.world;
    if(drawInfo.z==1)q.y=-q.y;
    if(drawInfo.z==2){q.xz-=q.y*keyLight.xz/max(.28,keyLight.y);q.y=.001+o.world.y*.0001;}
    o.pos=projectStage(q);return o;
}
float4 journeyPS(Hit i):SV_Target{
    streetClip(site.x,lens.xyz,i.world,drawInfo.z,keyLight.xyz);
    uint mat=(uint)drawInfo.x;float4 base=tex.Sample(linearClamp,i.uv);
    if(mat==19){
        // The same sapling is printed by day on 29 and by moonlight on 02.
        // Linear-light ratios fitted to the night grade of its opaque donor texels.
        if(site.x==2)base.rgb*=float3(.1312,.2017,.3415);
        return photoTreePixel(base,i.world.y,drawInfo.z,i.pos.xy);
    }
    if(viewport.z>.5){
        float4 q=projectStage(i.world);
        clip(terrainMask.SampleLevel(linearClamp,q.xy/q.w*float2(.5,-.5)+.5,0).a-.4);
    }
    if(mat==7||mat==21)clip(base.a-.26);
    float alpha=drawInfo.w;
    if(mat!=7)alpha*=base.a;
    clip(alpha-.012);
    if(drawInfo.z==2)return float4(saturate(i.world.y*.42),0,0,1);
    if(mat==10&&site.x==24){
        float density=saturate(base.a*1.22);
        return float4(lerp(float3(.060,.058,.059),float3(.006,.005,.006),density),alpha);
    }
    float3 n=normalize(i.n),eye=normalize(float3(0,lens.z,0)-i.world),L=normalize(keyLight.xyz);
    n=bumped(n,i.world,i.uv,detail.Sample(linearClamp,i.uv).xyz*2-1);
    if(mat==18){
        // The two bear pelts are matte scattering fibres, not chalk or
        // striped fabric. Fur facing the ice receives cool reflected fill.
        float sky=saturate(.49+.51*n.y),sun=smoothstep(-.30,1.,dot(n,L));
        float3 fill=lerp(float3(.29,.33,.40),float3(.68,.69,.74),sky)*radiance.w;
        float3 key=lerp(float3(.99,.95,.89),radiance.rgb,.65)*keyLight.w;
        float rim=pow(1-saturate(dot(n,eye)),3.)*saturate(.55+.45*dot(n,L));
        return float4(base.rgb*(fill+key*(.075+.56*sun)+key*.055*rim),alpha);
    }
    float3 ambient=lerp(float3(.43,.49,.64),float3(.70,.73,.80),saturate(n.y*.45+.55))*radiance.w;
    float wrap=mat==1?.29:mat==3?.23:.12;
    if(mat==3){
        float fibre=.5+.5*sin(i.local.x*441+i.local.z*167+sin(i.local.y*119)*1.64);
        base.rgb*=.89+.15*fibre;
    }
    float3 lit=base.rgb*(ambient+radiance.rgb*keyLight.w*wrapLight(n,L,wrap));
    if(facial.w==1){
        float scatter=saturate(.6-dot(n,L))*saturate(.4+dot(n,eye));
        lit+=base.rgb*float3(.074,.029,.018)*scatter;
    }else if(facial.w==2&&facial.x<.9){
        lit+=float3(.34,.32,.28)*pow(saturate(dot(n,normalize(L+eye))),82)*(1-facial.x);
    }
    if(mat==20)lit=float3(.067,.043,.024)*(.48+wrapLight(n,L,.2));
    if(mat==22)lit=float3(.33,.41,.48)*(.65+.55*wrapLight(n,L,.2));
    if(mat==27||mat==21)lit*=lerp(float3(.74,.85,.88),float3(.98,.97,.91),wrapLight(n,L,.1));
    if(mat==11){
        // Packed snow picks up blue skylight from the lane, then amber rim
        // light from the illuminated firs behind it, not a white frontal lamp.
        float3 snow=mirrorMap.SampleLevel(linearClamp,float2(.58,.92),3).rgb;
        float wrap=dot(n,normalize(float3(-.36,.82,-.52)))*.5+.5;
        float3 grain=.96+.036*sin(i.local.x*370+sin(i.local.y*483)+i.local.z*521);
        float ao=1-.21*exp(-abs(i.local.y-.69)*22)-.16*exp(-abs(i.local.y-1.13)*35);
        lit=(snow*.66+float3(.112,.14,.18))*(.55+.91*wrap)*ao*grain+
            float3(.36,.162,.061)*pow(saturate(dot(n,normalize(float3(.67,.31,-.42)))),2);
    }
    float rim=pow(1-saturate(dot(n,eye)),3.3);
    float spec=mat==5?.72:mat==8?.37:mat==4?.09:mat==1?.049:.020;
    lit+=radiance.rgb*spec*pow(saturate(dot(n,normalize(L+eye))),mat==5||mat==8?60.:24.);
    if(mat==5||mat==8){
        float3 ray=reflect(-eye,n);
        float2 coords=saturate(float2(.5+.28*ray.x,.48-.41*ray.y));
        float3 sheen=mirrorMap.SampleLevel(linearClamp,coords,3.6).rgb;
        lit+=sheen*lerp(base.rgb,1,.48)*(.19+.53*rim);
    }
    if(mat==2||mat==3)lit+=radiance.rgb*rim*wrapLight(n,L,.38)*(.016+.11*dot(base.rgb,float3(.3,.48,.22)));
    if(mat==6){
        float phase=dot(floor(i.local*2),float3(.73,.52,.28))+site.z;
        float pulse=.71+.24*sin(weather.x*.93+phase)+.10*sin(weather.x*2.81-phase);
        lit=base.rgb*(pulse+.30*pow(saturate(cos(weather.x*1.70+phase)),9))+float3(.045,.015,0);
    }
    return float4(lit,alpha);
}
float3 portableFire(float3 photo,float2 uv){
    [branch]if(hearth.z>0){
        float2 p=(uv*float2(1280,600)-hearth.xy)/hearth.z+float2(740,558);
        [branch]if(all(p>=float2(617,359))&&all(p<=float2(863,590))){
            float2 st=(p-float2(620,470))/float2(244,100);
            float4 fuel=hearthPhoto.SampleLevel(linearClamp,saturate(st),max(0.,-log2(hearth.z)));
            float silhouette=all(st>=0)&&all(st<=1)?fuel.a:0;
            float2 rel=(p-float2(740,551))/float2(115,33);
            float2 pool=(p-float2(740,553))/float2(137,42);float lit=saturate(1-dot(pool,pool));
            photo=photo*(1-.30*exp(-2.6*dot(rel,rel)))+float3(.12,.047,.006)*lit*lit;
            photo=lerp(photo,fuel.rgb*(.72+.11*sin(site.y*5.7+hearth.w)),silhouette);
            if(p.y<=569.)photo=cfBurn(photo,p,site.y+hearth.w,photo,1);
        }
    }
    return photo;
}
float4 stageComposite(Quad i):SV_Target{
    float2 uv=i.uv,px=1./float2(1280,600);
    float4 mask=detail.Sample(linearClamp,uv);float time=site.y;
    float river=mask.b*(site.x!=1&&site.x!=13&&site.x!=20&&site.x!=30&&!canyonRiverPlate(site.x));float2 v=uv;
    v.x+=px.x*river*.94*sin(time*1.13+uv.y*331.+1.5*sin(uv.x*29));
    v.y+=px.y*river*.33*cos(.79*time+uv.x*36+uv.y*211.);
    float3 photo=tex.Sample(linearClamp,v).rgb;
    photo=canyonRiverPhoto(photo,uv,site.x,time);
    if(site.x==1)photo=yellowstoneWater(photo,uv,mask.b,time);
    if(site.x==20){
        if(printInfo.y>.5)superiorIce(photo,mask,uv);
        else photo=superiorLake(photo,uv,mask.b,time);
    }
    if(site.x==21){
        float2 local=uv*float2(1280,600)-float2(400,436);
        [branch]if(all(local>=0)&&all(local<float2(224,96))){
            uint index=(uint)printInfo.x;
            float2 tile=float2(index%4,index/4)*float2(224,96);
            photo=townSign.SampleLevel(linearClamp,(tile+clamp(local,.5,float2(223.5,95.5)))/float2(896,288),0).rgb;
        }
    }
    photo=portableFire(photo,uv);
    photo=applySnowTracks(photo,uv,mask,site.x,(uint)site.w,site.y);
    photo=applyYetiSnow(photo,uv,mask.g);
    photo=applySnowballSnow(photo,uv,mask);
    photo=applyHillSnow(photo,uv,mask);
    float4 actor=figuresMap.Sample(linearClamp,uv)*.52;
    [unroll]for(int k=0;k<4;k++){float2 off=k==0?float2(.65,.43):k==1?float2(-.65,-.43):k==2?float2(-.43,.65):float2(.43,-.65);
        actor+=.12*figuresMap.Sample(linearClamp,uv+px*off);}
    if(lens.w>.5)actor*=mask.a;
    float coverage=0;
    [unroll]for(int s=0;s<7;s++){
        float a=s*2.4;float2 off=float2(cos(a),sin(a)*.5)*sqrt(s/7.)*(2.6+3.*shadowMap.Sample(linearClamp,uv).r);
        coverage+=shadowMap.Sample(linearClamp,uv+px*off).a/7;}
    float4 refl=mirrorMap.Sample(linearClamp,uv+px*float2(printInfo.y>.5?0:sin(uv.y*855.+time)*1.65,1.1));
    float mirror=mask.b*.23;
    photo*=1-mask.g*coverage*float3(.37,.32,.27);
    photo=photo*(1-mirror*refl.a)+refl.rgb*mirror*float3(.78,.86,.95);
    return float4(photo*(1-actor.a)+actor.rgb,1);
}
float flakeLayer(float2 frag,float size,float time,float layer){
    float2 q=frag/size;q.y-=time*(.23+.21*layer);q.x-=time*(.055+.044*layer)+.14*sin(time*.31+layer);
    float total=0;
    [unroll]for(int yy=-1;yy<=1;yy++)[unroll]for(int xx=-1;xx<=1;xx++){
        float2 tile=floor(q)+float2(xx,yy);
        float h=hash21(tile+layer*13.7),g=hash21(tile.yx+layer*34.7);
        float2 center=tile+float2(h+.15*sin(time*.62+g*17),g);
        float2 d=(q-center)*size;
        float radius=(.44+.72*layer)*(.58+.65*h);
        d.y*=.75;
        total+=smoothstep(radius+.65,radius*.30,length(d))*step(h,.16+.72*weather.y);
    }
    return saturate(total);
}
float twigDistance(float2 p,float2 a,float2 b){
        float2 d=b-a;return length(p-a-d*saturate(dot(p-a,d)/dot(d,d)));
    }
float closeCrystal(float2 px,float time){
        float2 q=(px-float2(16*time+10*sin(time*.34),69*time))/146;
        float2 cell=floor(q);
        float h=hash21(cell+17.4),g=hash21(cell.yx+55.1);
        if(h>.27*weather.y)return 0;
        float2 at=float2(.22+.52*g+.075*sin(time*.8+h*61),.22+.54*hash21(cell+97));
        float2 d=(frac(q)-at)*146;float r=6.3+6.1*g;
        if(dot(d,d)>(r+2)*(r+2))return 0;
        float turn=h*65+time*(.23+.65*g);
        float sine=sin(turn),cosine=cos(turn);d=mul(d,float2x2(cosine,-sine,sine,cosine));
        d.x/=max(.51,abs(cos(time*.78+h*91)));
        float angle=abs(frac(atan2(d.y,d.x)/1.04719755+.5)-.5)*1.04719755;
        float2 p=length(d)*float2(cos(angle),sin(angle));
        float dist=twigDistance(p,float2(0,0),float2(r,0));
        dist=min(dist,twigDistance(p,float2(.34*r,0),float2(.53*r,.19*r)));
        dist=min(dist,twigDistance(p,float2(.60*r,0),float2(.80*r,.17*r)));
        return (1-smoothstep(.27,1.19,dist))*(.50+.25*g);
    }
float4 atmospherePS(Quad i):SV_Target{
    float2 uv=i.uv,p=uv*float2(1280,600);
    float4 mask=detail.Sample(linearClamp,uv);
    float3 base=tex.Sample(linearClamp,uv).rgb;float t=weather.x;
    float3 emission=mirrorMap.Sample(linearClamp,uv).rgb;
    float exposed=1-figuresMap.Sample(linearClamp,uv).a*(lens.w>.5?mask.a:1.);
    if(site.x==22&&site.y>=0&&hearth.z>0)base=lerp(base,portableFire(base,uv),exposed);
    float circuit=floor(emission.b*17.+.01);
    float phase=circuit*2.39996+site.z;
    float sparklePhase=frac(emission.b*17)*6.28318+phase;
    float pulse=pow(saturate(cos(t*(1.75+.37*frac(circuit*.618))+sparklePhase)),13);
    float strength=.72+.40*sin(t*.86+phase)+.13*sin(t*2.15+sparklePhase)+.65*pulse;
    if(site.x==14 && length((p-float2(308,106))/float2(22,23))<1.2)
        strength=.58+1.07*pow(saturate(cos(t*.93)),7);
    float3 lamp=shadowMap.Sample(linearClamp,uv).rgb;
    float energy=clamp(emission.r*.89+emission.g*.37,0,1)*exposed;
    base=max(0,base+lamp*energy*(strength-1));
    base+=(lamp*.69+float3(.20,.13,.055))*emission.g*.19*pulse*exposed;
    float glimmer=pow(saturate(cos(t*(1.13+.44*frac(circuit*.38))+sparklePhase*3.1)),24);
    base+=emission.r*(.13+.12*lamp)*glimmer*exposed;
    if(site.y>=0)base=canyonFire(base,uv,t,(int)site.x,lamp,exposed);
    base=village31Air(base,uv,site.y,(int)site.x,exposed);
    if(weather.z>0){
        float x=uv.x,a=(site.x==22?.175:site.x==17?.25:.33)+.103*sin(x*5.8+t*.087+site.z)+.048*sin(x*13.5-t*.106);
        float rayX=x+.041*(uv.y-a)*sin(6*x+t*.09);
        float ray=.50+.23*sin(rayX*97+5.3*sin(x*17+t*.2))+.16*sin(rayX*183+3*sin(x*39-t*.3))+.10*sin(rayX*326+t*.48);
        float curtain=exp(-abs(uv.y-a)*(uv.y>a?49:12))*(.34+.76*ray)*(.69+.31*sin(x*7-t*.42));
        float rear=a-.11-.048*sin(x*12+t*.13);
        float veil=exp(-abs(uv.y-rear)*24)*(.35+.25*cos(x*69-t*.47));
        float3 hue=lerp(float3(.031,.43,.151),float3(.20,.078,.38),saturate(.08+.25*sin(x*3+t*.093)+3.9*(a-uv.y)));
        base+=(hue*curtain+float3(.030,.118,.122)*veil)*mask.a*weather.z*exposed;
    }
    if(weather.w>=0&&weather.w<1){
        float2 from=float2(1090,48),to=float2(610,187);
        float2 head=lerp(from,to,weather.w),axis=normalize(from-to),v=p-head;
        float along=dot(v,axis),distanceToWake=length(v-axis*clamp(along,0,85));
        base+=float3(.61,.75,.92)*exp(-distanceToWake*distanceToWake*.43)*exp(-max(0,along)*.045)*mask.a*sin(weather.w*3.14159);
    }
    if(weather.y>.003){
        float a=flakeLayer(p,30,t,.41)*.30+flakeLayer(p,57,t,1.03)*.47+flakeLayer(p,97,t,1.85)*.60;
        base=lerp(base,float3(.80,.84,.90),saturate(a*weather.y));
        base=lerp(base,float3(.83,.88,.95),closeCrystal(p,t)*smoothstep(.14,.64,weather.y));
    }
    return float4(base,1);
}
float4 dissolvePS(Quad i):SV_Target{
    float blend=saturate(site.w);
    return lerp(tex.Sample(linearClamp,i.uv),detail.Sample(linearClamp,i.uv),blend);
}
