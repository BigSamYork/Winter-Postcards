cbuffer Scene : register(b0) {
    float4 joint[51];
    float4 place;   // x, y, z, yaw
    float4 drawInfo;    // material, actor, geometry pass, clock
    float4 viewport;
    float4 contacts[6];
    float4 facial,eyeMark;
};
Texture2D tex : register(t0);
Texture2D detail : register(t1);
Texture2D mirrorMap : register(t2);
Texture2D shadowMap : register(t3);
Texture2D figuresMap : register(t4);
#ifdef RINK_NOVELTY
Texture2D noveltyKnit : register(t9);
#endif
SamplerState linearClamp : register(s0);
struct Vertex {float3 p:POSITION;float3 n:NORMAL;float2 uv:TEXCOORD;float4 weight:BLENDWEIGHT;uint4 bone:BLENDINDICES;};
struct Hit {float4 pos:SV_Position;float3 world:TEXCOORD0;float3 n:TEXCOORD1;float2 uv:TEXCOORD2;float3 local:TEXCOORD3;};
float3 transformed(float3 v,float w,uint bone){
    float4 q=float4(v,w);uint i=bone*3;
    return float3(dot(q,joint[i]),dot(q,joint[i+1]),dot(q,joint[i+2]));
}
float3 yaw(float3 v){float c=cos(place.w),s=sin(place.w);return float3(c*v.x+s*v.z,v.y,-s*v.x+c*v.z);}
float4 camera(float3 p){
    float z=-p.z;return float4(p.x*(1050./640.),(p.y-2.25)*(1050./300.)+(1.-170./300.)*z,z*1.003-.12,z);
}
void expression(inout Vertex v){
    [branch]if(facial.w>0 && abs(v.p.y-eyeMark.y)<.12 && v.p.z>eyeMark.z-.022){
        float s=eyeMark.x;
        float3 d=(float3(abs(v.p.x),v.p.y,v.p.z)-eyeMark.xyz)*eyeMark.w;
        if(facial.w==3){
            // These are textured brow cards, not eyelids. Keep a card rigid;
            // a per-vertex blink stretches the hidden underside onto the cheek.
            v.p.y+=s*.095*facial.z;
        }else if(facial.w==2){
            v.p.y-=s*(d.y+.04)*(.93*facial.x);
            v.p.z-=s*.16*facial.x;
        }else{
            float lid=exp(-3.3*d.x*d.x-3.8*d.y*d.y)*(1-smoothstep(.22,.50,d.y));
            float brow=exp(-3*d.x*d.x-8*(d.y-.49)*(d.y-.49));
            v.p.y+=s*(.19*facial.z*brow-facial.x*(d.y+.065)*1.20*lid);
            v.p.z+=s*.16*facial.x*lid;
            if(facial.w==1){
                float2 corner=float2((d.x+.23)*1.65,(d.y+2.10)*1.54);
                float smile=facial.y*exp(-dot(corner,corner));
                v.p.xy+=float2(sign(v.p.x)*.094,.171)*s*smile;
            }
        }
    }
}
Hit actorVS(Vertex v){
    expression(v);
    Hit o;float3 p=0,n=0;
    [unroll]for(int k=0;k<4;k++){p+=transformed(v.p,1,v.bone[k])*v.weight[k];n+=transformed(v.n,0,v.bone[k])*v.weight[k];}
#ifdef RINK_FESTIVE
    if(drawInfo.x==71 && v.uv.y<.56){
        // Bridge the jacket's raised shoulder blades between the pinned knot
        // and the first free joint. Both faces get the same correction, with
        // zero displacement/slope at its ends. UV.x is NOT a fringe angle.
        float s=saturate((v.uv.y-.035)/.525),h=s*(1-s);
        float pad=drawInfo.y==1?.049:drawInfo.y==2?.027:.026;
        float3 back=transformed(float3(0,0,-1),0,1);
        p+=back*(16*pad*h*h);
        float who=drawInfo.y, side=who==0?-1:1;
        float co=cos(3.141593*v.uv.y);
        float3 bindT=float3(side*(.116+.125664*co),-.18-.224*v.uv.y,-(.48+.025*who)-.047124*co);
        float3 tangent=0;
        [unroll]for(int j=0;j<3;j++)tangent+=transformed(bindT,0,v.bone[j])*v.weight[j];
        float slope=(32*pad/.525)*h*(1-2*s)/(max(.001,length(tangent))*(who==1?1.10:who==2?1.01:.98));
        tangent=normalize(tangent);
        n=n*(1+slope*dot(back,tangent))-tangent*(slope*dot(back,n));
    }
#endif
    o.world=yaw(p)+place.xyz;o.n=yaw(n);o.uv=v.uv;o.local=v.p;float3 q=o.world;
    if(drawInfo.z==1)q.y=-q.y;
    if(drawInfo.z==2){float3 light=float3(-3.9,3.14,-14.3);float f=q.y/max(.3,light.y-q.y);q.xz+=(q.xz-light.xz)*f;q.y=.002+o.world.y*.0003;}
    o.pos=camera(q);return o;
}
float3 bumped(float3 n,float3 p,float2 uv,float3 map){
    float3 ex=ddx(p),ey=ddy(p);float2 u=ddx(uv),v=ddy(uv);
    float3 px=cross(ey,n),py=cross(n,ex);
    float3 T=px*u.x+py*v.x,B=px*u.y+py*v.y;
    float scale=rsqrt(max(1.e-13,max(dot(T,T),dot(B,B))));
    return normalize(n*max(.45,map.z)+(T*map.x+B*map.y)*scale*.78);
}
float wrapLight(float3 n,float3 l,float wrap){return saturate((dot(n,l)+wrap)/(1+wrap));}
float4 actorPS(Hit i):SV_Target{
    int mat=(int)drawInfo.x;
    float4 a=tex.Sample(linearClamp,i.uv);
    if(mat==4||mat==3)clip(a.a-.34);
    if(drawInfo.z==2)return float4(saturate(i.world.y*.55),0,0,1);
    float3 n=normalize(i.n),eye=normalize(float3(0,2.25,0)-i.world);
    float3 lampA=float3(-3.9,3.14,-14.3)-i.world,lampB=float3(2.04,2.60,-14.5)-i.world;
    float3 L=normalize(lampA),R=normalize(lampB);
    float3 F=normalize(float3(-3.8,3.4,-3)-i.world);
    if(mat==1
#ifdef RINK_FESTIVE
        ||mat==74
#endif
    )n=bumped(n,i.world,i.uv,detail.Sample(linearClamp,i.uv).xyz*2-1);
    float3 albedo=a.rgb; // diffuse resources use hardware sRGB decoding
    if(mat==5)albedo=float3(.046,.037,.033);
    if(mat==2)albedo=drawInfo.y==0?float3(.53,.47,.38):drawInfo.y==1?float3(.051,.040,.035):float3(.18,.14,.12);
    if(mat==6)albedo=float3(.078,.091,.105);
    if(mat==8)albedo=drawInfo.y==1?float3(.12,.065,.036):float3(.44,.38,.30);
    if(mat==9)albedo=float3(.045,.032,.03);
    if(mat==10)albedo=drawInfo.y==1?float3(.12,.10,.074):float3(.66,.62,.51);
    if(mat==11)albedo=drawInfo.y==0?float3(.22,.18,.15):float3(.085,.079,.086);
    if(mat==7)albedo=drawInfo.y==0?float3(.42,.115,.075):float3(.12,.30,.35);
    if(mat==1&&i.local.y>.91){
        float top=smoothstep(.91,1.06,i.local.y);
        if(drawInfo.y==0)albedo=lerp(albedo,float3(.57,.065,.115)*(dot(albedo,float3(.25,.60,.15))*3.5+.06),top*.91);
        if(drawInfo.y==2)albedo=lerp(albedo,float3(.09,.35,.38)*(dot(albedo,float3(.25,.60,.15))*4+.09),top*.86);
    }
    if(mat==1&&i.local.y<1.01){
        float denim=saturate((albedo.b-albedo.r)*14)*saturate((1.01-i.local.y)/.12);
        albedo=lerp(albedo,albedo*float3(.54,.49,.51),denim);
    }
    if(mat==0)albedo*=float3(.85,.80,.77);
#ifdef RINK_FESTIVE
    // The derivative pack partitions actual coat islands from the denim. Dye
    // every panel (including sleeve and hem), retaining the donor's modeling.
    if(mat==74){
        float value=dot(a.rgb,float3(.23,.64,.13));
        float3 dye=drawInfo.y==0?float3(.47,.018,.043):
                   drawInfo.y==1?float3(.021,.225,.095):float3(.32,.018,.031);
        albedo=dye*clamp(.25+1.30*sqrt(value),.28,1.36);
        if(drawInfo.y==2){
#ifdef RINK_NOVELTY
            float u=atan2(i.local.x,i.local.z-.018)/6.283185+.25;
            float h=(1.434-i.local.y)/.452;
            float2 st=float2(u,h);
            float3 stitch=noveltyKnit.SampleGrad(linearClamp,float2(frac(u),saturate(h)),ddx(st),ddy(st)).rgb;
            float cuff=abs(i.local.x)>.225 ? .54+.40*cos(i.local.y*142):0.;
            albedo=lerp(stitch,float3(.052,.20,.07),saturate(cuff))*(.67+.50*sqrt(value));
#else
            // A narrow Nordic yoke on the claret pullover, knit around the
            // torso in bind space (not projected from the view or onto jeans).
            float phase=atan2(i.local.x,i.local.z-.018)*1.909859;
            float x=2*abs(frac(phase+.5)-.5);
            float y=abs(i.local.y-1.325-.021*saturate(abs(i.local.x)/.17));
            float diamond=1-smoothstep(.08,.23,abs(x+y/.024-.90));
            float pearl=1-smoothstep(.18,.31,max(x,y/.024));
            float piping=1-smoothstep(.0018,.004,abs(y-.034));
            float yoke=max(piping,max(diamond,pearl))*(1-smoothstep(.170,.195,abs(i.local.x)));
            albedo=lerp(albedo,float3(.57,.42,.28)*(.65+.46*sqrt(value)),.78*yoke);
#endif
        }
    }
    if(mat>=70&&mat<=75&&mat!=74){
        float2 cloth=i.uv;
        float2 yarn=cloth*(mat==70?float2(.60,4.4):mat==72?float2(3.8,2.6):mat==73?float2(3.,1.4):float2(.83,3.4));
        float loop=tex.SampleGrad(linearClamp,frac(yarn),ddx(yarn),ddy(yarn)).r;
        float3 cream=float3(.88,.77,.59),berry=float3(.46,.021,.045),fir=float3(.023,.17,.088);
        float3 main=drawInfo.y==0?fir:drawInfo.y==1?berry:float3(.71,.62,.43);
        float3 accent=drawInfo.y==2?berry:cream;
        if(mat==72)albedo=float3(.54,.023,.043);
        if(mat==73)albedo=float3(.87,.82,.71);
        if(mat==70){
            float rib=.5+.5*cos(cloth.x*18.84956);
            albedo=lerp(main,accent,.20*smoothstep(.64,.94,rib));
        }
        if(mat==71||mat==75){
            // Two woven border stripes and a knitted herringbone band. Keep
            // the repeat in material UVs; it travels with the turning cloth.
            float t=cloth.y;
            float band=1-smoothstep(.009,.019,abs(t-.872));
            band=max(band,1-smoothstep(.008,.015,abs(t-.975)));
            float diamond=abs(frac(cloth.x*7.)-.5);
            band=max(band,.75*(1-smoothstep(.006,.013,abs(t-.923-(diamond-.25)*.047))));
            albedo=lerp(main,accent,band);
            float selvage=smoothstep(.86,.99,abs(cos(cloth.x*6.283185)));
            albedo*=1.-.21*selvage;
            if(t>.997)albedo=lerp(main,accent,.58);
        }
        albedo*=mat==71||mat==75?.62+1.65*loop:.83+.66*loop;
    }
#endif
    float wrap=mat==0?.28:.12;
    float3 irradiance=lerp(float3(.40,.40,.75),float3(.34,.41,.64),n.y*.5+.5)
                      +float3(1.72,1.03,.52)*wrapLight(n,L,wrap)*clamp(35/(6+dot(lampA,lampA)),.40,1.50)
                      +float3(1.00,.72,.48)*wrapLight(n,R,wrap)*clamp(28/(6+dot(lampB,lampB)),.42,1.45)
                      +float3(.73,.66,.65)*wrapLight(n,F,wrap);
    float3 lit=albedo*irradiance;
    float rim=pow(1-saturate(dot(n,eye)),3.);
    float expn=mat==6?88:mat==2||mat==3?56:mat==4?30:18;
    float spec=mat==6?.90:mat==3?.17:mat==2?.106:mat==0?.035:mat==4?.045:.018;
    lit+=spec*(float3(1,.77,.56)*pow(saturate(dot(n,normalize(L+eye))),expn)+.62*pow(saturate(dot(n,normalize(R+eye))),expn));
    if(mat==6)lit+=lerp(float3(.03,.04,.08),float3(.65,.60,.54),pow(abs(n.y),.7))*(.30+.50*rim);
    if(mat==0)lit+=float3(.016,.004,.002)*wrapLight(-n,L,.2)*rim;
    if(mat==1||mat==7)lit+=float3(.05,.035,.03)*rim*wrapLight(n,L,.3);
    if(mat==7||mat==8||mat==11){
        float2 weave=float2(i.local.x+.79*i.local.z,i.local.y)*6.6;
        float knit=tex.SampleGrad(linearClamp,frac(weave),ddx(weave),ddy(weave)).r;
        lit*=.71+.98*knit;lit+=float3(.025,.018,.016)*rim;
    }
    // Distant faces receive a little atmospheric fill from the rink lamps.
    lit=lerp(lit,float3(.29,.24,.29),.011+.004*saturate((-i.world.z-7)/4));
    return float4(lit,1);
}
struct Quad {float4 p:SV_Position;float2 uv:TEXCOORD0;};
Quad quadVS(uint id:SV_VertexID){Quad o;float2 uv=float2((id<<1)&2,id&2);o.uv=uv;o.p=float4(uv*float2(2,-2)+float2(-1,1),0,1);return o;}
float4 icePS(Quad i):SV_Target{
    float2 uv=i.uv;float3 photo=tex.Sample(linearClamp,uv).rgb;
    float ice=detail.Sample(linearClamp,uv).b;
    float2 px=1./float2(1280,600);
    // The photographic plate has a soft lens response. Filter premultiplied
    // figure coverage with its color, otherwise bright outlines appear.
    float4 people=figuresMap.Sample(linearClamp,uv)*.40;
    people+=.15*(figuresMap.Sample(linearClamp,uv+px*float2(.77,.43))+figuresMap.Sample(linearClamp,uv-px*float2(.77,.43))+
                 figuresMap.Sample(linearClamp,uv+px*float2(.43,-.77))+figuresMap.Sample(linearClamp,uv-px*float2(.43,-.77)));
    if(ice<.001)return float4(photo*(1-people.a)+people.rgb,1);
    float grain=dot(photo,float3(.23,.61,.16));
    float groove=dot(tex.Sample(linearClamp,uv+px*float2(3,1)).rgb,float3(.23,.61,.16))-grain;
    float2 displacement=float2(sin(uv.y*902+grain*13)*.8+groove*5,groove*9)*px;
    float4 reflected=0;float penumbra=0;
    float blur=2.0+5.*shadowMap.Sample(linearClamp,uv).r;
    const float2 taps[9]={float2(0,0),float2(.36,.87),float2(-.94,.18),float2(.71,-.64),float2(-.26,-.94),float2(.97,.39),float2(-.70,.73),float2(-.50,-.41),float2(.19,-.48)};
    float rough=1.6+3.*saturate((uv.y-.48)*2.5);
    [unroll]for(int k=0;k<9;k++){
        float wt=k==0?.20:.10;
        reflected+=mirrorMap.Sample(linearClamp,uv+displacement+taps[k]*px*float2(rough*.85,rough*1.95))*wt;
        penumbra+=shadowMap.Sample(linearClamp,uv+taps[k]*px*float2(blur,blur*.64)).a*wt;
    }
    float f=ice*(.23-.065*grain);
    float groundZ=-(2.25*1050.)/max(1.,uv.y*600.-170.);
    float2 ground=float2((uv.x*1280.-640.)*(-groundZ)/1050.,groundZ);float contact=0;
    [unroll]for(int foot=0;foot<6;foot++){
        float2 off=ground-contacts[foot].xz;float y=contacts[foot].y;
        float2 along=float2(sin(contacts[foot].w),cos(contacts[foot].w));
        float d=dot(off,along)/(.14+y*.16);float s=dot(off,float2(along.y,-along.x))/(.039+y*.13);
        contact+=exp(-1.15*(d*d+s*s))*exp(-13*max(0,y));
    }
    float3 base=photo*(1-ice*(.21*penumbra+.39*saturate(contact)));
    float3 surface=base*(1-reflected.a*f)+reflected.rgb*f*float3(.83,.88,.98);
    return float4(surface*(1-people.a)+people.rgb,1);
}
float4 copyPS(Quad i):SV_Target{return tex.Sample(linearClamp,i.uv);}
