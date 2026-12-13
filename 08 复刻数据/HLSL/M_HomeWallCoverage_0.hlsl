
if(dot(float2(FaceX,FaceY),float2(FaceX,FaceY))<.25) return Source.rgb;
// This stage runs at primary raster resolution. Depth gathers detect edges and
// perforated wall coverage; interiors of the same surface retain full detail.
float2 viewUV=GetViewportUV(Parameters);
float4 colorSize=GetSceneTextureBufferSize(14);
float2 center=floor(ViewportUVToSceneTextureUV(viewUV,14)*colorSize.xy);
float4 depthSize=GetSceneTextureBufferSize(1);
float2 depthCenter=floor(ViewportUVToSceneTextureUV(viewUV,1)*depthSize.xy);
float lo=1.e19,hi=-1.e19;
[unroll] for(int iy=0;iy<4;++iy) { [unroll] for(int ix=0;ix<4;++ix) {
    float2 depthUV=ClampSceneTextureUV((depthCenter+float2(ix,iy)-.5)*depthSize.zw,1);
    float z=SceneTextureLookup(depthUV,1,false).r;
    lo=min(lo,z);
    hi=max(hi,z);
}}
if(hi-lo<5.) return Source.rgb;
float3 accumulated=0.;
[unroll] for(int y=0;y<2;++y) { [unroll] for(int x=0;x<2;++x) {
    // Each bilinear tap blends 2x2 primary texels in exactly equal weights.
    float2 boundary=center+float2(2*x,2*y);
    accumulated+=SceneTextureLookup(ClampSceneTextureUV(boundary*colorSize.zw,14),14,true).rgb;
}}
return accumulated*.25;
