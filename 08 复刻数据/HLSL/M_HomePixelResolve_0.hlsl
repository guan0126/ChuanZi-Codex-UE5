
float2 viewUV=GetViewportUV(Parameters);
float2 viewSize=GetSceneTextureViewSize(14).xy;
float2 grid=float2(640.,max(1.,round(640.*viewSize.y/viewSize.x)));
float2 block=(floor(viewUV*grid)+.5)/grid;
float3 rgb=Source.rgb*0.;
if(dot(float2(FaceX,FaceY),float2(FaceX,FaceY))<.25){
    // Preserve the original preview filter outside gameplay.
    [unroll] for(int iy=0;iy<3;++iy) { [unroll] for(int ix=0;ix<3;++ix) {
        float2 sampleUV=saturate(block+(float2(ix,iy)-1.)/(3.*grid));
        rgb+=SceneTextureLookup(ViewportUVToSceneTextureUV(sampleUV,14),14,true).rgb/9.;
    }}
    return rgb;
}
float4 bufferSize=GetSceneTextureBufferSize(14);
float2 center=floor(ViewportUVToSceneTextureUV(block,14)*bufferSize.xy+.5);
// Even a small game pixel must integrate a full 4x4 native coverage tile.
// At 4K use an 8x8 footprint instead. A sample midway between four
// texel centres is their exact mean. No Bayer phase survives a full tile.
int quadrants=clamp((int)round(.25*viewSize.x/grid.x),1,4);
int pairs=2*quadrants;
[loop] for(int iy=0;iy<pairs;++iy) { [loop] for(int ix=0;ix<pairs;++ix) {
    float2 texelBoundary=center + 2.*float2(ix,iy) + (1.-pairs);
    float2 uv=ClampSceneTextureUV(texelBoundary*bufferSize.zw,14);
    rgb+=SceneTextureLookup(uv,14,true).rgb;
}}
return rgb/(pairs*pairs);
