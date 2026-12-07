// Call immediately after sampling the sRGB albedo in journeyPS, before lighting.
float4 photoTreePixel(float4 plateColor,float worldHeight,float mode,float2 pixel){
    // Ordered coverage rather than blended transparent depth. In the gaps the
    // animal, terrain and reflection remain independently depth-testable.
    static const float rank[16]={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
    uint2 q=uint2(pixel)&3;
    clip(plateColor.a-max(.08,(rank[q.x+4*q.y]+.5)/16.));
    if(mode==2)return float4(saturate(worldHeight*.42),0,0,1);
    return float4(plateColor.rgb,1);
}
