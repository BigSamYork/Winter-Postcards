#ifndef WINTER_STREET_HLSLI
#define WINTER_STREET_HLSLI
Texture2D<float4> streetDepth : register(t14);
void streetClip(float plate,float3 lens,float3 world,float mode,float3 key){
    [branch]if(plate==11 || plate==25){
        if(mode==1)world.y=-world.y;
        if(mode==2){world.xz-=world.y*key.xz/max(.28,key.y);world.y=.001+world.y*.0001;}
        float z=-world.z;
        // Use the active picture, not SV_Position: shadows and the window can be different sizes.
        float2 px=float2(640,lens.y)+float2(world.x,lens.z-world.y)*(lens.x/z);
        float shift=plate==25?80.:0.;
        int2 texel=(int2)floor((px-float2(0,shift))*2.);
        // D3D Load returns zero outside the atlas. Do not filter contact heights across edges.
        float contact=round(255.*streetDepth.Load(int3(texel,0)).r);
        if(contact>0){
            float propZ=lens.z*lens.x/(contact+340.+shift-lens.y);
            clip(propZ-z+.005);
        }
    }
}
#endif
