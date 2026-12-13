float2 p=float2(900+dot(Surface.xy,float2(-0.9063078,0.4226183))/3.6,460+dot(Surface.xy,float2(-0.4226183,-0.9063078))/3.6);
int curr=(int)round(HomeVisibleMask), prev=(int)round(HomePreviousMask);
// Raised outer faces of public passage walls
float publicWallLip=0.;
if(Surface.z>2. && !((all(p>=float2(1032.6,751.5)) && all(p<=float2(1263.6,908.5))) || (all(p>=float2(656,525)) && all(p<=float2(900,680))) || (all(p>=float2(552,286)) && all(p<=float2(967.6,460))) || (all(p>=float2(780,152)) && all(p<=float2(967.6,286))) || (all(p>=float2(967.6,338)) && all(p<=float2(1167.6,460))))) publicWallLip=2.1*smoothstep(2.,10.,Surface.z);
float2 vis=0;
float2 s1=float2((curr & 1)!=0,(prev & 1)!=0);
if(all(p>=float2(1030.6,749.5)) && all(p<=float2(1265.6,910.5))) vis=max(vis,s1);
float2 s2=float2((curr & 2)!=0,(prev & 2)!=0);
if(all(p>=float2(965.6,678)) && all(p<=float2(1265.6,753.5))) vis=max(vis,s2);
float2 s3=float2((curr & 4)!=0,(prev & 4)!=0);
if(all(p>=float2(898,523)) && all(p<=float2(969.6,682))) vis=max(vis,s3);
float2 s4=float2((curr & 8)!=0,(prev & 8)!=0);
if(all(p>=float2(654,458)) && all(p<=float2(902,527))) vis=max(vis,s4);
if(all(p>=float2(965.6,458)) && all(p<=float2(1119.6,527))) vis=max(vis,s4);
float2 s5=float2((curr & 16)!=0,(prev & 16)!=0);
if(all(p>=float2(654,523)) && all(p<=float2(902,682))) vis=max(vis,s5);
float2 s6=float2((curr & 32)!=0,(prev & 32)!=0);
if(all(p>=float2(550,284)) && all(p<=float2(969.6,462))) vis=max(vis,s6);
float2 s7=float2((curr & 64)!=0,(prev & 64)!=0);
if(all(p>=float2(778,150)) && all(p<=float2(969.6,288))) vis=max(vis,s7);
float2 s8=float2((curr & 128)!=0,(prev & 128)!=0);
if(all(p>=float2(965.6,336)) && all(p<=float2(1169.6,462))) vis=max(vis,s8);
float2 s9=float2((curr & 256)!=0,(prev & 256)!=0);
if(all(p>=float2(152,326)) && all(p<=float2(554,422))) vis=max(vis,s9);
float2 s10=float2((curr & 512)!=0,(prev & 512)!=0);
if(all(p>=float2(46,56)) && all(p<=float2(156,330))) vis=max(vis,s10);
float2 s11=float2((curr & 1024)!=0,(prev & 1024)!=0);
if(all(p>=float2(898,678)) && all(p<=float2(969.6,753.5))) vis=max(vis,s11);
float2 s12=float2((curr & 2048)!=0,(prev & 2048)!=0);
if(all(p>=float2(898,458)) && all(p<=float2(969.6,527))) vis=max(vis,s12);
float2 s13=float2((curr & 4096)!=0,(prev & 4096)!=0);
if(all(p>=float2(46,326)) && all(p<=float2(156,422))) vis=max(vis,s13);
{
            float d=(p.x-154)*1, lateral=abs(p.y-374);
            float openness=1., hw=46*openness;
            if(((all(p+publicWallLip>=float2(153,327)) && all(p-publicWallLip<=float2(553,421)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.-smoothstep(0.,33.3333333,d); // Public passage luminance
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s13*(1.-s9)*openness*reach*sides);
            }
        }
{
            float d=(p.x-154)*-1, lateral=abs(p.y-374);
            float openness=1., hw=46*openness;
            if(((all(p+publicWallLip>=float2(47,327)) && all(p-publicWallLip<=float2(155,421)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.-smoothstep(0.,33.3333333,d); // Public passage luminance
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s9*(1.-s13)*openness*reach*sides);
            }
        }
{
            float d=(p.y-328)*-1, lateral=abs(p.x-101);
            float openness=1., hw=53*openness;
            if(((all(p+publicWallLip>=float2(47,57)) && all(p-publicWallLip<=float2(155,329)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.-smoothstep(0.,33.3333333,d); // Public passage luminance
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s13*(1.-s10)*openness*reach*sides);
            }
        }
{
            float d=(p.y-328)*1, lateral=abs(p.x-101);
            float openness=1., hw=53*openness;
            if(((all(p+publicWallLip>=float2(47,327)) && all(p-publicWallLip<=float2(155,421)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.-smoothstep(0.,33.3333333,d); // Public passage luminance
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s10*(1.-s13)*openness*reach*sides);
            }
        }
{
            float d=(p.x-900)*1, lateral=abs(p.y-492.5);
            float openness=1., hw=32.5*openness;
            if(((all(p+publicWallLip>=float2(899,459)) && all(p-publicWallLip<=float2(968.6,526)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.-smoothstep(0.,33.3333333,d); // Public passage luminance
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s4*(1.-s12)*openness*reach*sides);
            }
        }
{
            float d=(p.x-900)*-1, lateral=abs(p.y-492.5);
            float openness=1., hw=32.5*openness;
            if(((all(p+publicWallLip>=float2(655,459)) && all(p-publicWallLip<=float2(901,526))) || (all(p+publicWallLip>=float2(966.6,459)) && all(p-publicWallLip<=float2(1118.6,526)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.-smoothstep(0.,33.3333333,d); // Public passage luminance
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s12*(1.-s4)*openness*reach*sides);
            }
        }
{
            float d=(p.x-967.6)*-1, lateral=abs(p.y-492.5);
            float openness=1., hw=32.5*openness;
            if(((all(p+publicWallLip>=float2(899,459)) && all(p-publicWallLip<=float2(968.6,526)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.-smoothstep(0.,33.3333333,d); // Public passage luminance
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s4*(1.-s12)*openness*reach*sides);
            }
        }
{
            float d=(p.x-967.6)*1, lateral=abs(p.y-492.5);
            float openness=1., hw=32.5*openness;
            if(((all(p+publicWallLip>=float2(655,459)) && all(p-publicWallLip<=float2(901,526))) || (all(p+publicWallLip>=float2(966.6,459)) && all(p-publicWallLip<=float2(1118.6,526)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.-smoothstep(0.,33.3333333,d); // Public passage luminance
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s12*(1.-s4)*openness*reach*sides);
            }
        }
{
            float d=(p.x-967.6)*1, lateral=abs(p.y-715.75);
            float openness=1., hw=35.75*openness;
            if(((all(p+publicWallLip>=float2(966.6,679)) && all(p-publicWallLip<=float2(1264.6,752.5)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.-smoothstep(0.,33.3333333,d); // Public passage luminance
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s11*(1.-s2)*openness*reach*sides);
            }
        }
{
            float d=(p.x-967.6)*-1, lateral=abs(p.y-715.75);
            float openness=1., hw=35.75*openness;
            if(((all(p+publicWallLip>=float2(899,679)) && all(p-publicWallLip<=float2(968.6,752.5)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.-smoothstep(0.,33.3333333,d); // Public passage luminance
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s2*(1.-s11)*openness*reach*sides);
            }
        }
{
            float d=(p.y-680)*-1, lateral=abs(p.x-933.8);
            float openness=1., hw=33.8*openness;
            if(((all(p+publicWallLip>=float2(899,524)) && all(p-publicWallLip<=float2(968.6,681)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.-smoothstep(0.,33.3333333,d); // Public passage luminance
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s11*(1.-s3)*openness*reach*sides);
            }
        }
{
            float d=(p.y-680)*1, lateral=abs(p.x-933.8);
            float openness=1., hw=33.8*openness;
            if(((all(p+publicWallLip>=float2(899,679)) && all(p-publicWallLip<=float2(968.6,752.5)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.-smoothstep(0.,33.3333333,d); // Public passage luminance
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s3*(1.-s11)*openness*reach*sides);
            }
        }
{
            float d=(p.y-525)*-1, lateral=abs(p.x-933.8);
            float openness=1., hw=33.8*openness;
            if(((all(p+publicWallLip>=float2(899,459)) && all(p-publicWallLip<=float2(968.6,526)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.-smoothstep(0.,33.3333333,d); // Public passage luminance
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s3*(1.-s12)*openness*reach*sides);
            }
        }
{
            float d=(p.y-525)*1, lateral=abs(p.x-933.8);
            float openness=1., hw=33.8*openness;
            if(((all(p+publicWallLip>=float2(899,524)) && all(p-publicWallLip<=float2(968.6,681)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.-smoothstep(0.,33.3333333,d); // Public passage luminance
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s12*(1.-s3)*openness*reach*sides);
            }
        }
{
            float d=(p.y-751.5)*1, lateral=abs(p.x-1226.1);
            float openness=saturate(abs(BedDoor)/85.), hw=18.5*openness;
            if(((all(p>=float2(1031.6,750.5)) && all(p<=float2(1264.6,909.5)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s2*(1.-s1)*openness*reach*sides);
            }
        }
{
            float d=(p.y-751.5)*-1, lateral=abs(p.x-1226.1);
            float openness=saturate(abs(BedDoor)/85.), hw=18.5*openness;
            if(((all(p>=float2(966.6,679)) && all(p<=float2(1264.6,752.5)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s1*(1.-s2)*openness*reach*sides);
            }
        }
{
            float d=(p.y-460)*1, lateral=abs(p.x-750.5);
            float openness=saturate(abs(LivingDoor)/85.), hw=41.5*openness;
            if(((all(p>=float2(655,459)) && all(p<=float2(901,526))) || (all(p>=float2(966.6,459)) && all(p<=float2(1118.6,526)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s6*(1.-s4)*openness*reach*sides);
            }
        }
{
            float d=(p.y-460)*-1, lateral=abs(p.x-750.5);
            float openness=saturate(abs(LivingDoor)/85.), hw=41.5*openness;
            if(((all(p>=float2(551,285)) && all(p<=float2(968.6,461)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s4*(1.-s6)*openness*reach*sides);
            }
        }
{
            float d=(p.x-900)*1, lateral=abs(p.y-632.5);
            float openness=saturate(abs(BedLock)/85.), hw=18.5*openness;
            if(((all(p>=float2(899,524)) && all(p<=float2(968.6,681)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s5*(1.-s3)*openness*reach*sides);
            }
        }
{
            float d=(p.x-900)*-1, lateral=abs(p.y-632.5);
            float openness=saturate(abs(BedLock)/85.), hw=18.5*openness;
            if(((all(p>=float2(655,524)) && all(p<=float2(901,681)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s3*(1.-s5)*openness*reach*sides);
            }
        }
{
            float d=(p.y-460)*1, lateral=abs(p.x-1067.6);
            float openness=saturate(abs(StoreLock)/85.), hw=19*openness;
            if(((all(p>=float2(655,459)) && all(p<=float2(901,526))) || (all(p>=float2(966.6,459)) && all(p<=float2(1118.6,526)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s8*(1.-s4)*openness*reach*sides);
            }
        }
{
            float d=(p.y-460)*-1, lateral=abs(p.x-1067.6);
            float openness=saturate(abs(StoreLock)/85.), hw=19*openness;
            if(((all(p>=float2(966.6,337)) && all(p<=float2(1168.6,461)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s4*(1.-s8)*openness*reach*sides);
            }
        }
{
            float d=(p.y-286)*1, lateral=abs(p.x-867.2);
            float openness=1., hw=43.2*openness;
            if(((all(p>=float2(551,285)) && all(p<=float2(968.6,461)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s7*(1.-s6)*openness*reach*sides);
            }
        }
{
            float d=(p.y-286)*-1, lateral=abs(p.x-867.2);
            float openness=1., hw=43.2*openness;
            if(((all(p>=float2(779,151)) && all(p<=float2(968.6,287)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s6*(1.-s7)*openness*reach*sides);
            }
        }
{
            float d=(p.x-552)*1, lateral=abs(p.y-375);
            float openness=saturate(abs(PowerDoor)/85.), hw=37*openness;
            if(((all(p>=float2(551,285)) && all(p<=float2(968.6,461)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s9*(1.-s6)*openness*reach*sides);
            }
        }
{
            float d=(p.x-552)*-1, lateral=abs(p.y-375);
            float openness=saturate(abs(PowerDoor)/85.), hw=37*openness;
            if(((all(p>=float2(153,327)) && all(p<=float2(553,421)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s6*(1.-s9)*openness*reach*sides);
            }
        }

// Apply the room visibility to the colour at this very same depth.
float3 rgb=Source.rgb;
if(dot(float2(FaceX,FaceY),float2(FaceX,FaceY))<.25) return rgb;
float roomVisibility=saturate(lerp(vis.y,vis.x,HomeSightBlend));
return lerp(float3(.002,.0017,.003),rgb,roomVisibility);