#include "../RibbonRink/rink.hlsl"
#include "Build/show_clock.inc"
#ifdef WINTER_COMBINED
#include "../WinterJourney/Tracks/yeti.hlsli"
#endif

Hit forestVS(Vertex v){
    // Reject inactive carried/committed skins before the joint transforms. All
    // vertices of a primitive have the same interval. Keep the PS test too:
    // cameo actors are drawn through the shared postcard vertex shader.
    if(drawInfo.y==2 && v.uv.y>1.5 && (viewport.x<v.uv.x||viewport.x>=v.uv.y)){
        Hit hidden=(Hit)0;hidden.pos=float4(-4,-4,2,1);return hidden;
    }
    Hit o=actorVS(v);
    int mat=(int)drawInfo.x;
    if(o.world.y < -6){o.pos=float4(-4,-4,2,1);return o;}
    if(mat==21){
        float wind=.0043*sin(viewport.x*1.04+5.7*o.local.y+1.8*o.local.z)+.0019*sin(2.13*viewport.x+8*o.local.x);
        o.world.x+=wind*(.35+.65*saturate(o.local.y*.48))*v.uv.x;
    }
    float3 q=o.world;
    if(drawInfo.z==2){q.x+=q.y*.96;q.z-=q.y*.39;q.y=.002+.0003*o.world.y;}
    o.pos=camera(q);return o;
}
float3 skyColor(float3 v){
    float2 uv=float2(.5+atan2(v.x,-v.z)*.151,.43-asin(clamp(v.y,-1,1))*.42);
    return mirrorMap.SampleLevel(linearClamp,saturate(uv),3).rgb;
}
float4 forestPS(Hit i):SV_Target{
    int m=(int)drawInfo.x;float who=drawInfo.y;
    float4 a=tex.Sample(linearClamp,i.uv);
    // Both endpoints of an interval are authored into each complete
    // piece. The moving and committed skins exchange at exactly one
    // instant on every pass (including shadows and the cameo camera).
    if(who==2 && i.uv.y>1.5 && (m==23||m==24||m==25||m==54||(m>=30&&m<44)||(m>=56&&m<70)||(m>=72&&m<=78))){
        if(viewport.x<i.uv.x||viewport.x>=i.uv.y)discard;
        if(viewport.w==100&&(m==24||m==54))discard;
        if(viewport.w==101&&m>=56&&m<70)discard;
    }
    if(m==4||m==3||m==21)clip(a.a-(m==21?.235:.34));
    if(drawInfo.z==2)return float4(saturate(i.world.y*.46),0,0,1);
    float3 n=normalize(i.n),v=normalize(float3(0,2.25,0)-i.world);
    float3 sun=normalize(float3(-.83,.80,.40)),halfV=normalize(sun+v);
    float3 base=a.rgb;
    float cavity=1;
    if(m==1){
        n=bumped(n,i.world,i.uv,detail.Sample(linearClamp,i.uv).xyz*2-1);
        float cloth=dot(a.rgb,float3(.28,.58,.14));
        float coat=smoothstep(.58,.72,i.local.y);
        float3 trousers=(who<.5?float3(.63,.039,.034):float3(.025,.35,.095))*(.21+2.9*cloth);
        base=lerp(trousers,who<.5?float3(.076,.26,.116)*(.18+3.6*cloth):
                       float3(.41,.069,.050)*(.2+4.1*cloth),coat*.93);
    }
    if(m==2)base=float3(.13,.066,.032);
    if(m==5)base=who<.5?float3(.19,.106,.049):float3(.185,.154,.115);
    if(m==7)base=float3(.43,.214,.068);
    if(m==8)base=who<.5?float3(.46,.045,.034):float3(.04,.21,.115);
    if(m==9)base=float3(.045,.025,.018);
    if(m==10)base=float3(.32,.245,.15);
    if(m==11)base=float3(.18,.14,.10);
    if(m==12)base=float3(.084,.044,.024);
    if(m==15||m==25||m==44)base=float3(.56,.284,.052);
    if(m==7||m==8||m==11){
        float2 weave=float2(i.local.x+.72*i.local.z,i.local.y)*7.5;
        base*=.72+1.1*tex.SampleGrad(linearClamp,frac(weave),ddx(weave),ddy(weave)).r;
    }
    if(m==20||m==26){
        float grain=.5+.5*sin(i.local.y*18+sin(i.local.z*157+3*cos(i.local.x*65))*2.3+i.local.x*248);
        base=(m==20?float3(.105,.058,.029):float3(.42,.226,.088))*(.62+.42*grain);
    }
    if(m==21||m==22){
        float distance=length(i.local.xz)/max(.10,.84*pow(saturate(1-(i.local.y-.18)/2.46),.82));
        cavity=.43+.48*saturate(distance);
        if(m==21){
            float whorl=sin(i.local.y*65+8*i.local.x+2*sin(12*i.local.z));
            float dust=saturate((whorl-.32)*1.6)*smoothstep(.35,.85,i.uv.x);
            base=lerp(base*float3(.70,.80,.71)*(.48+.52*i.uv.x),float3(.37,.43,.42),dust*.75);
        }
        else base=float3(.67,.73,.77);
    }
    if(m==23)base=float3(.027,.046,.032);
    if(m==54)base=float3(.19,.12,.050);
    if(m==24){
        float glint=.92+.08*sin(viewport.x*2.5+i.local.y*8);
#ifdef WINTER_COMBINED
        float circuit=floor(i.local.y*4.)+.61*floor(i.local.x*3);
        glint=.77+.28*sin(viewport.x*.97+circuit*2)+.08*sin(viewport.x*3.03+circuit)+.34*pow(saturate(cos(viewport.x*1.43-circuit)),9);
        float t=viewport.x-WORKSHOP_BLINK;
        if(t>=0){
            float beat=sin(t*3.3-.85*circuit)+.43*sin(t*1.65+circuit*.47);
            float pulse=smoothstep(-.32,.37,beat);
            float3 jewel=lerp(float3(1.7,.067,.018),float3(.09,1.10,.28),step(.5,frac(circuit*.411)));
            return float4(lerp(float3(1.45,.64,.19)*glint,jewel*(.14+1.32*pulse),smoothstep(0,1.75,t)),1);
        }
#endif
        float warm=.67+.33*sin(i.local.y*22+i.local.x*27+i.uv.x);
        return float4(lerp(float3(1.5,.51,.10),float3(1.65,1.05,.44),warm)*glint,1);
    }
    bool extra=m>=56&&m<70;
    if(m==72)base=float3(.40,.016,.027);
    if(m==73)base=float3(.70,.40,.093);
    if(m==74)base=float3(.68,.012,.024);
    if(m==75)base=float3(.89,.82,.65);
    if(m==77)base=float3(.55,.029,.045);
    if(m==78)base=float3(.035,.36,.25);
    if((m>=30&&m<44)||extra){
        uint choice=((uint)(extra?m-54:m-30)+(uint)viewport.y)&3u;
        base=choice==0?float3(.48,.027,.037):choice==1?float3(.57,.31,.07):choice==2?float3(.064,.31,.27):float3(.44,.52,.58);
        if((m==31||m==36||m==40)&&abs(i.local.y+.09+.005*sin(atan2(i.local.x,i.local.z)*6))<.0032)
            base=lerp(base,float3(.63,.39,.13),.76);
    }
    float lambert=wrapLight(n,sun,m==0?.26:.12);
    float3 amb=lerp(float3(.52,.61,.79),float3(.68,.75,.82),.5+.5*n.y);
    float3 lit=base*cavity*(amb+float3(1.22,.84,.50)*lambert);
    if(m==0)lit=base*(amb*.92+float3(1.12,.74,.52)*lambert);
    float fres=pow(1-saturate(dot(n,v)),3);
    if((m>=30&&m<=44)||extra||m==15||m==25||m==73||m==77||m==78){
        float3 reflection=skyColor(reflect(-v,n));
        lit=lit*.53+reflection*(.38+.34*fres)*lerp(base,1,.42)+float3(1,.81,.49)*pow(saturate(dot(n,halfV)),58)*1.6;
        if(m==44)lit+=base*.16;
    }else{
        lit+=float3(.86,.67,.46)*pow(saturate(dot(n,halfV)),m==2?43.:20.)*(m==0?.046:m==2?.10:.018);
        if(m==72)lit+=float3(.28,.047,.049)*(.15+.85*fres);
        if(m==74||m==75)lit+=float3(.9,.75,.66)*pow(saturate(dot(n,halfV)),34)*.35;
        if(m==1||m==8||m==7)lit+=float3(.045,.035,.026)*fres*lambert;
    }
#ifdef WINTER_COMBINED
    // Cool moonlight balanced against installed tree lamps, not the old
    // afternoon sun. Keep enough sky fill for faces and ladder contact.
    float lamps=smoothstep(5.9,82,viewport.x);
    float range=length(i.world.xz-float2(2.11672,-8.23171));
    lit=lit*float3(.32,.39,.54)+base*float3(.40,.20,.061)*lamps*exp(-range*1.48);
    if(m==44)lit+=base*float3(.32,.22,.08);
    if(m>=72&&m<=78)lit+=base*float3(.25,.125,.055)*lamps;
#endif
    return float4(lit,1);
}
float4 forestComposite(Quad i):SV_Target{
    float2 uv=i.uv,px=1./float2(1280,600);float3 bg=tex.Sample(linearClamp,uv).rgb;
    float ground=detail.Sample(linearClamp,uv).g;
#ifdef WINTER_COMBINED
    bg=applyYetiSnow(bg,uv,ground);
#endif
    float4 people=figuresMap.Sample(linearClamp,uv)*.60;
    people+=.10*(figuresMap.Sample(linearClamp,uv+px*float2(.66,.38))+figuresMap.Sample(linearClamp,uv-px*float2(.66,.38))+
                 figuresMap.Sample(linearClamp,uv+px*float2(.38,-.66))+figuresMap.Sample(linearClamp,uv-px*float2(.38,-.66)));
    float coverage=0,penumbra=2.6+5*shadowMap.Sample(linearClamp,uv).r;
    [unroll]for(int k=0;k<12;k++){
        float angle=k*2.39996;float2 delta=float2(cos(angle),sin(angle)*.57)*sqrt((k+.5)/12.)*penumbra*px;
        coverage+=shadowMap.Sample(linearClamp,uv+delta).a/12;
    }
    float z=-2362.5/max(1.,uv.y*600-170);float2 g=float2((uv.x*1280-640)*(-z)/1050,z);
    float contact=0;
    [unroll]for(int j=0;j<6;j++){float2 d=g-contacts[j].xz;contact+=exp(-dot(d,d)/(j<4?.004:.009))*exp(-12*max(0,contacts[j].y));}
    bg*=1-ground*(float3(.37,.32,.25)*coverage+.24*saturate(contact));
    float3 color=bg*(1-people.a)+people.rgb;
    float dissolve=1;
#ifndef WINTER_COMBINED
    dissolve=smoothstep(0,1.1,viewport.x)*(1-smoothstep(WORKSHOP_CYCLE-1.7,WORKSHOP_CYCLE,viewport.x));
#endif
    return float4(color*dissolve,1);
}
