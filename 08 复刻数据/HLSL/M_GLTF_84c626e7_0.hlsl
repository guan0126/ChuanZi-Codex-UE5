{
#if MATERIAL_TANGENTSPACENORMAL
	const float3 T = float3(1,0,0);
#else
	const float3 T = normalize(SurfaceTangent);
#endif
	return T;
}