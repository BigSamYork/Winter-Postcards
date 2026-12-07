#ifndef LANTERN_VILLAGE_31_AIR
#define LANTERN_VILLAGE_31_AIR
float village31Plume(float2 p,float2 pot,float t,float lengthPx,float wind,float offset){
    float h=(pot.y-p.y)/lengthPx;
    if(h<=0.||h>=1.)return 0.;
    float w=1.7+8.2*h;
    float phase=t*.89-h*11.1+offset;
    float center=pot.x+wind*h*h+(1.+6.*h)*sin(phase*.76+offset)*h;
    float dist=(p.x-center)/w;
    float strand=exp(-2.6*dist*dist)+.41*exp(-5.3*(dist-.72*sin(phase))*(dist-.72*sin(phase)));
    return strand*(.60+.32*sin(phase)+.08*sin(phase*2.1-dist))*
           smoothstep(0.,.055,h)*(1.-smoothstep(.34,1.,h));
}
// Supply linear composited RGB, normalized active-picture UV, local seconds,
// plate ID and 1 - figure coverage. Does not sample or animate Christmas bulbs.
float3 village31Air(float3 base,float2 uv,float seconds,int plate,float exposed){
    if(plate!=31)return base;
    float2 p=uv*float2(1280.,600.);
    float mist=village31Plume(p,float2(1113.,176.),seconds,69.,23.,1.1)
              +village31Plume(p,float2(650.,217.),seconds,48.,15.,4.6);
    // A resident passes behind each of the joiner's half curtains, never over
    // the surrounding frame. One short sweep per interval, not flashing glass.
    float2 q=p-float2(975.,351.);
    float pane=(step(0.,q.x)-step(25.,q.x)+step(34.,q.x)-step(57.,q.x))
              *smoothstep(0.,2.,q.y)*(1.-smoothstep(46.,50.,q.y));
    float clock=frac((seconds+3.0)/23.);
    float center=lerp(-14.,73.,saturate(clock/.31));
    float distanceFromCurtain=(q.x-center-.12*(q.y-23.))/7.8;
    float guest=.27*exp(-distanceFromCurtain*distanceFromCurtain)*(1.-smoothstep(.28,.34,clock));
    base*=1.-pane*guest*exposed;
    return lerp(base,float3(.49,.49,.53),saturate(.25*mist*exposed));
}
#endif
