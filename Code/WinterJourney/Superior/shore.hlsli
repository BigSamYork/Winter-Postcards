#ifndef SUPERIOR_SHORE_ICE
#define SUPERIOR_SHORE_ICE
Texture2D shoreSheet : register(t15);
void superiorIce(inout float3 photo,inout float4 mask,float2 uv){
    float4 sheet=shoreSheet.SampleLevel(linearClamp,uv,0);
    photo=lerp(photo,sheet.rgb,sheet.a);
    mask.g=sheet.a;        // receive shadows only on the sheet
    mask.b=.59*sheet.a;    // faint, stationary skate reflections
}
#endif
