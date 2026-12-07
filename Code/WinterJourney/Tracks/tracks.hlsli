#ifndef WINTER_GROUND_SNOW_TRACKS
#define WINTER_GROUND_SNOW_TRACKS
#include "layout.h"
#include "Build/laps.hlsli"
#include "yeti.hlsli"
Texture2DArray<uint4> snowCutterMap : register(t7); // fore soles, hind soles, steel runners
Texture2D<uint4> snowSledMap : register(t8);        // slat bed and steel shoes

float2 snowTrackRelief(uint4 q, float t, float period) {
    if (!q.x) return 0;
    float2 bounds=float2(q.xy)/2048.-16.;
    float lap=floor((t-bounds.x)/period);
    float2 contact=bounds+lap*period;
    if(contact.y<0.) return 0;
    float age=max(0.,t-contact.y);
    // A re-strike refreshes existing snow, never cuts a hole in the previous lap.
    float ramp=smoothstep(0.,.055,t-max(0.,contact.x));
    float oldAge=max(0.,t-contact.y+period);
    float2 fresh=.36+float2(.64,.64)*exp2(-age/float2(7.5,15.));
    float2 old=contact.y>=period ? .36+.64*exp2(-oldAge/float2(7.5,15.)) : 0;
    return lerp(old,fresh,ramp)*float2((float(q.z)-32768.)/32767.,float(q.w)/65535.);
}

float2 snowTrackTap(int2 p,uint story,float seconds,float period) {
    if(p.x<0 || p.x>=SNOW_W) return 0;
    if(story==2){
        p.y-=SLED_Y;if(p.y<0||p.y>=SLED_H)return 0;
        return snowTrackRelief(snowSledMap.Load(int3(p,0)),seconds,period);
    }
    p.y-=CUTTER_Y;if(p.y<0||p.y>=CUTTER_H)return 0;
    float2 best=0;
    // Fore and hind often strike almost the same hole; select the stronger
    // depression instead of darkening it twice. The runners are farther out.
    [unroll]for(int k=0;k<3;++k){
        float2 r=snowTrackRelief(snowCutterMap.Load(int4(p,k,0)),seconds,period);
        if(abs(r.x)+r.y>abs(best.x)+best.y)best=r;
    }
    return best;
}

// Linear plate colour, fixed active-picture UV, existing full RGBA guide.
// story is an explicit per-card selector, NOT the numeric value of winter::Story.
float3 applySnowTracks(float3 photo,float2 uv,float4 guide,float plate,uint story,float seconds) {
    if(plate!=26 || (story!=1 && story!=2) || guide.g<=0. || seconds<=0.)return photo;
    float2 p=uv*float2(SNOW_W,SNOW_H)-.5;
    int y=story==1?CUTTER_Y:SLED_Y,h=story==1?CUTTER_H:SLED_H;
    [branch]if(p.y<y-1 || p.y>=y+h)return photo;
    int2 b=int2(floor(p));float2 f=frac(p);
    float period=story==1?SNOW_CUTTER_LAP:SNOW_SLED_LAP;
    // Decode time *before* filtering: interpolating an empty/future timestamp
    // across a silhouette would stamp a line ahead of the actor.
    float2 r=lerp(lerp(snowTrackTap(b,story,seconds,period),snowTrackTap(b+int2(1,0),story,seconds,period),f.x),
                  lerp(snowTrackTap(b+int2(0,1),story,seconds,period),snowTrackTap(b+1,story,seconds,period),f.x),f.y);
    float3 change=photo*(min(0.,r.x)*float3(.43,.39,.34)-r.y*float3(.22,.19,.15))
                 +(photo+float3(.16,.15,.14))*max(0.,r.x)*float3(.48,.45,.40);
    return max(0,photo+guide.g*change);
}
#endif
