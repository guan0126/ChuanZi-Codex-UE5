
#if SHADOW_DEPTH_SHADER
return 1.;
#else
if(dot(float2(FaceX,FaceY),float2(FaceX,FaceY))<.25) return 1.;
float2 p=float2(900+dot(Surface.xy,float2(-0.9063078,0.4226183))/3.6,460+dot(Surface.xy,float2(-0.4226183,-0.9063078))/3.6);
int curr=(int)round(HomeVisibleMask), prev=(int)round(HomePreviousMask);
// Raised outer faces of public passage walls
float publicWallLip=0.;
if(Surface.z>2. && !((all(p>=float2(1032.6,751.5)) && all(p<=float2(1263.6,908.5))) || (all(p>=float2(656,525)) && all(p<=float2(900,680))) || (all(p>=float2(552,286)) && all(p<=float2(967.6,460))) || (all(p>=float2(780,152)) && all(p<=float2(967.6,286))) || (all(p>=float2(967.6,338)) && all(p<=float2(1167.6,460))))) publicWallLip=2.1*smoothstep(2.,10.,Surface.z);
float2 vis=0;
float2 s1=float2((curr & 1)!=0,(prev & 1)!=0);
float2 s2=float2((curr & 2)!=0,(prev & 2)!=0);
float2 s3=float2((curr & 4)!=0,(prev & 4)!=0);
float2 s4=float2((curr & 8)!=0,(prev & 8)!=0);
float2 s5=float2((curr & 16)!=0,(prev & 16)!=0);
float2 s6=float2((curr & 32)!=0,(prev & 32)!=0);
float2 s7=float2((curr & 64)!=0,(prev & 64)!=0);
float2 s8=float2((curr & 128)!=0,(prev & 128)!=0);
float2 s9=float2((curr & 256)!=0,(prev & 256)!=0);
float2 s10=float2((curr & 512)!=0,(prev & 512)!=0);
float2 s11=float2((curr & 1024)!=0,(prev & 1024)!=0);
float2 s12=float2((curr & 2048)!=0,(prev & 2048)!=0);
float2 s13=float2((curr & 4096)!=0,(prev & 4096)!=0);
int owner=(int)round(Ownership); vis=float2((owner & curr)!=0,(owner & prev)!=0);
if(vis.x<.99 || vis.y<.99){
if((owner & 256)!=0){
            float d=(p.x-154)*1, lateral=abs(p.y-374);
            float openness=1., hw=46*openness;
            if(((all(p+publicWallLip>=float2(153,327)) && all(p-publicWallLip<=float2(553,421)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.; // Public passage luminance is applied in the post process
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s13*(1.-s9)*openness*reach*sides);
            }
        }
if((owner & 4096)!=0){
            float d=(p.x-154)*-1, lateral=abs(p.y-374);
            float openness=1., hw=46*openness;
            if(((all(p+publicWallLip>=float2(47,327)) && all(p-publicWallLip<=float2(155,421)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.; // Public passage luminance is applied in the post process
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s9*(1.-s13)*openness*reach*sides);
            }
        }
if((owner & 512)!=0){
            float d=(p.y-328)*-1, lateral=abs(p.x-101);
            float openness=1., hw=53*openness;
            if(((all(p+publicWallLip>=float2(47,57)) && all(p-publicWallLip<=float2(155,329)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.; // Public passage luminance is applied in the post process
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s13*(1.-s10)*openness*reach*sides);
            }
        }
if((owner & 4096)!=0){
            float d=(p.y-328)*1, lateral=abs(p.x-101);
            float openness=1., hw=53*openness;
            if(((all(p+publicWallLip>=float2(47,327)) && all(p-publicWallLip<=float2(155,421)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.; // Public passage luminance is applied in the post process
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s10*(1.-s13)*openness*reach*sides);
            }
        }
if((owner & 2048)!=0){
            float d=(p.x-900)*1, lateral=abs(p.y-492.5);
            float openness=1., hw=32.5*openness;
            if(((all(p+publicWallLip>=float2(899,459)) && all(p-publicWallLip<=float2(968.6,526)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.; // Public passage luminance is applied in the post process
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s4*(1.-s12)*openness*reach*sides);
            }
        }
if((owner & 8)!=0){
            float d=(p.x-900)*-1, lateral=abs(p.y-492.5);
            float openness=1., hw=32.5*openness;
            if(((all(p+publicWallLip>=float2(655,459)) && all(p-publicWallLip<=float2(901,526))) || (all(p+publicWallLip>=float2(966.6,459)) && all(p-publicWallLip<=float2(1118.6,526)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.; // Public passage luminance is applied in the post process
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s12*(1.-s4)*openness*reach*sides);
            }
        }
if((owner & 2048)!=0){
            float d=(p.x-967.6)*-1, lateral=abs(p.y-492.5);
            float openness=1., hw=32.5*openness;
            if(((all(p+publicWallLip>=float2(899,459)) && all(p-publicWallLip<=float2(968.6,526)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.; // Public passage luminance is applied in the post process
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s4*(1.-s12)*openness*reach*sides);
            }
        }
if((owner & 8)!=0){
            float d=(p.x-967.6)*1, lateral=abs(p.y-492.5);
            float openness=1., hw=32.5*openness;
            if(((all(p+publicWallLip>=float2(655,459)) && all(p-publicWallLip<=float2(901,526))) || (all(p+publicWallLip>=float2(966.6,459)) && all(p-publicWallLip<=float2(1118.6,526)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.; // Public passage luminance is applied in the post process
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s12*(1.-s4)*openness*reach*sides);
            }
        }
if((owner & 2)!=0){
            float d=(p.x-967.6)*1, lateral=abs(p.y-715.75);
            float openness=1., hw=35.75*openness;
            if(((all(p+publicWallLip>=float2(966.6,679)) && all(p-publicWallLip<=float2(1264.6,752.5)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.; // Public passage luminance is applied in the post process
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s11*(1.-s2)*openness*reach*sides);
            }
        }
if((owner & 1024)!=0){
            float d=(p.x-967.6)*-1, lateral=abs(p.y-715.75);
            float openness=1., hw=35.75*openness;
            if(((all(p+publicWallLip>=float2(899,679)) && all(p-publicWallLip<=float2(968.6,752.5)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.; // Public passage luminance is applied in the post process
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s2*(1.-s11)*openness*reach*sides);
            }
        }
if((owner & 4)!=0){
            float d=(p.y-680)*-1, lateral=abs(p.x-933.8);
            float openness=1., hw=33.8*openness;
            if(((all(p+publicWallLip>=float2(899,524)) && all(p-publicWallLip<=float2(968.6,681)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.; // Public passage luminance is applied in the post process
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s11*(1.-s3)*openness*reach*sides);
            }
        }
if((owner & 1024)!=0){
            float d=(p.y-680)*1, lateral=abs(p.x-933.8);
            float openness=1., hw=33.8*openness;
            if(((all(p+publicWallLip>=float2(899,679)) && all(p-publicWallLip<=float2(968.6,752.5)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.; // Public passage luminance is applied in the post process
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s3*(1.-s11)*openness*reach*sides);
            }
        }
if((owner & 2048)!=0){
            float d=(p.y-525)*-1, lateral=abs(p.x-933.8);
            float openness=1., hw=33.8*openness;
            if(((all(p+publicWallLip>=float2(899,459)) && all(p-publicWallLip<=float2(968.6,526)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.; // Public passage luminance is applied in the post process
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s3*(1.-s12)*openness*reach*sides);
            }
        }
if((owner & 4)!=0){
            float d=(p.y-525)*1, lateral=abs(p.x-933.8);
            float openness=1., hw=33.8*openness;
            if(((all(p+publicWallLip>=float2(899,524)) && all(p-publicWallLip<=float2(968.6,681)))) && d>=0 && d<33.3333333 && openness>.001){
                float reach=1.; // Public passage luminance is applied in the post process
                float sides=1.-smoothstep(max(0.,hw+publicWallLip-1.),hw+publicWallLip+1.,lateral);
                vis=max(vis,s12*(1.-s3)*openness*reach*sides);
            }
        }
if((owner & 1)!=0){
            float d=(p.y-751.5)*1, lateral=abs(p.x-1226.1);
            float openness=saturate(abs(BedDoor)/85.), hw=18.5*openness;
            if(((all(p>=float2(1031.6,750.5)) && all(p<=float2(1264.6,909.5)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s2*(1.-s1)*openness*reach*sides);
            }
        }
if((owner & 2)!=0){
            float d=(p.y-751.5)*-1, lateral=abs(p.x-1226.1);
            float openness=saturate(abs(BedDoor)/85.), hw=18.5*openness;
            if(((all(p>=float2(966.6,679)) && all(p<=float2(1264.6,752.5)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s1*(1.-s2)*openness*reach*sides);
            }
        }
if((owner & 8)!=0){
            float d=(p.y-460)*1, lateral=abs(p.x-750.5);
            float openness=saturate(abs(LivingDoor)/85.), hw=41.5*openness;
            if(((all(p>=float2(655,459)) && all(p<=float2(901,526))) || (all(p>=float2(966.6,459)) && all(p<=float2(1118.6,526)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s6*(1.-s4)*openness*reach*sides);
            }
        }
if((owner & 32)!=0){
            float d=(p.y-460)*-1, lateral=abs(p.x-750.5);
            float openness=saturate(abs(LivingDoor)/85.), hw=41.5*openness;
            if(((all(p>=float2(551,285)) && all(p<=float2(968.6,461)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s4*(1.-s6)*openness*reach*sides);
            }
        }
if((owner & 4)!=0){
            float d=(p.x-900)*1, lateral=abs(p.y-632.5);
            float openness=saturate(abs(BedLock)/85.), hw=18.5*openness;
            if(((all(p>=float2(899,524)) && all(p<=float2(968.6,681)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s5*(1.-s3)*openness*reach*sides);
            }
        }
if((owner & 16)!=0){
            float d=(p.x-900)*-1, lateral=abs(p.y-632.5);
            float openness=saturate(abs(BedLock)/85.), hw=18.5*openness;
            if(((all(p>=float2(655,524)) && all(p<=float2(901,681)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s3*(1.-s5)*openness*reach*sides);
            }
        }
if((owner & 8)!=0){
            float d=(p.y-460)*1, lateral=abs(p.x-1067.6);
            float openness=saturate(abs(StoreLock)/85.), hw=19*openness;
            if(((all(p>=float2(655,459)) && all(p<=float2(901,526))) || (all(p>=float2(966.6,459)) && all(p<=float2(1118.6,526)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s8*(1.-s4)*openness*reach*sides);
            }
        }
if((owner & 128)!=0){
            float d=(p.y-460)*-1, lateral=abs(p.x-1067.6);
            float openness=saturate(abs(StoreLock)/85.), hw=19*openness;
            if(((all(p>=float2(966.6,337)) && all(p<=float2(1168.6,461)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s4*(1.-s8)*openness*reach*sides);
            }
        }
if((owner & 32)!=0){
            float d=(p.y-286)*1, lateral=abs(p.x-867.2);
            float openness=1., hw=43.2*openness;
            if(((all(p>=float2(551,285)) && all(p<=float2(968.6,461)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s7*(1.-s6)*openness*reach*sides);
            }
        }
if((owner & 64)!=0){
            float d=(p.y-286)*-1, lateral=abs(p.x-867.2);
            float openness=1., hw=43.2*openness;
            if(((all(p>=float2(779,151)) && all(p<=float2(968.6,287)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s6*(1.-s7)*openness*reach*sides);
            }
        }
if((owner & 32)!=0){
            float d=(p.x-552)*1, lateral=abs(p.y-375);
            float openness=saturate(abs(PowerDoor)/85.), hw=37*openness;
            if(((all(p>=float2(551,285)) && all(p<=float2(968.6,461)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s9*(1.-s6)*openness*reach*sides);
            }
        }
if((owner & 256)!=0){
            float d=(p.x-552)*-1, lateral=abs(p.y-375);
            float openness=saturate(abs(PowerDoor)/85.), hw=37*openness;
            if(((all(p>=float2(153,327)) && all(p<=float2(553,421)))) && d>=0 && d<41.6666667 && openness>.001){
                float reach=1.-smoothstep(0.,41.6666667,d);
                float sides=1.-smoothstep(max(0.,hw-1.),hw+1.,lateral);
                vis=max(vis,s6*(1.-s9)*openness*reach*sides);
            }
        }
}
float reveal=saturate(lerp(vis.y,vis.x,HomeSightBlend));
if(reveal<.001) return 0.;
// Home foreground corridor coverage
float2 roomCover=0.; int possible=(int)round(Scope);
if(possible!=0 && Surface.z>0.){
float ramp=clamp(Surface.z,2.,52.);
if((possible & (curr|prev) & 1)!=0){
{

        float2 slabIn=(float2(1263.6,908.5)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(1032.6,751.5)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
roomCover=max(roomCover,s1*rayCoverage);
}
}
if((possible & (curr|prev) & 2)!=0){
{

        float2 slabIn=(float2(1263.6,751.5)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(967.6,680)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
roomCover=max(roomCover,s2*rayCoverage);
}
}
if((possible & (curr|prev) & 4)!=0){
{

        float2 slabIn=(float2(967.6,680)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(900,525)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
roomCover=max(roomCover,s3*rayCoverage);
}
}
if((possible & (curr|prev) & 8)!=0){
{

        float2 slabIn=(float2(900,525)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(656,460)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
roomCover=max(roomCover,s4*rayCoverage);
}
{

        float2 slabIn=(float2(1117.6,525)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(967.6,460)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
roomCover=max(roomCover,s4*rayCoverage);
}
}
if((possible & (curr|prev) & 16)!=0){
{

        float2 slabIn=(float2(900,680)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(656,525)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
roomCover=max(roomCover,s5*rayCoverage);
}
}
if((possible & (curr|prev) & 32)!=0){
{

        float2 slabIn=(float2(967.6,460)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(552,286)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
roomCover=max(roomCover,s6*rayCoverage);
}
}
if((possible & (curr|prev) & 64)!=0){
{

        float2 slabIn=(float2(967.6,286)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(780,152)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
roomCover=max(roomCover,s7*rayCoverage);
}
}
if((possible & (curr|prev) & 128)!=0){
{

        float2 slabIn=(float2(1167.6,460)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(967.6,338)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
roomCover=max(roomCover,s8*rayCoverage);
}
}
if((possible & (curr|prev) & 256)!=0){
{

        float2 slabIn=(float2(552,420)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(154,328)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
roomCover=max(roomCover,s9*rayCoverage);
}
}
if((possible & (curr|prev) & 512)!=0){
{

        float2 slabIn=(float2(154,328)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(48,58)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
roomCover=max(roomCover,s10*rayCoverage);
}
}
if((possible & (curr|prev) & 1024)!=0){
{

        float2 slabIn=(float2(967.6,751.5)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(900,680)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
roomCover=max(roomCover,s11*rayCoverage);
}
}
if((possible & (curr|prev) & 2048)!=0){
{

        float2 slabIn=(float2(967.6,525)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(900,460)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
roomCover=max(roomCover,s12*rayCoverage);
}
}
if((possible & (curr|prev) & 4096)!=0){
{

        float2 slabIn=(float2(154,420)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(48,328)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
roomCover=max(roomCover,s13*rayCoverage);
}
}
if((possible & 256)!=0 && ((curr|prev) & 4096)!=0){

        float2 slabIn=(float2(187.3333333,420)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(154,328)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
float pathDepth=(p.x+.5*(rayStart+rayEnd)*(-0.1343582)-154)*(1.);
float previewStrength=1.-smoothstep(0.,33.3333333,max(0.,pathDepth));
roomCover=max(roomCover,s13*(1.-s9)*(rayCoverage*previewStrength));
}
if((possible & 4096)!=0 && ((curr|prev) & 256)!=0){

        float2 slabIn=(float2(154,420)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(120.6666667,328)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
float pathDepth=(p.x+.5*(rayStart+rayEnd)*(-0.1343582)-154)*(-1.);
float previewStrength=1.-smoothstep(0.,33.3333333,max(0.,pathDepth));
roomCover=max(roomCover,s9*(1.-s13)*(rayCoverage*previewStrength));
}
if((possible & 512)!=0 && ((curr|prev) & 4096)!=0){

        float2 slabIn=(float2(154,328)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(48,294.6666667)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
float pathDepth=(p.y+.5*(rayStart+rayEnd)*(-0.3691461)-328)*(-1.);
float previewStrength=1.-smoothstep(0.,33.3333333,max(0.,pathDepth));
roomCover=max(roomCover,s13*(1.-s10)*(rayCoverage*previewStrength));
}
if((possible & 4096)!=0 && ((curr|prev) & 512)!=0){

        float2 slabIn=(float2(154,361.3333333)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(48,328)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
float pathDepth=(p.y+.5*(rayStart+rayEnd)*(-0.3691461)-328)*(1.);
float previewStrength=1.-smoothstep(0.,33.3333333,max(0.,pathDepth));
roomCover=max(roomCover,s10*(1.-s13)*(rayCoverage*previewStrength));
}
if((possible & 2048)!=0 && ((curr|prev) & 8)!=0){

        float2 slabIn=(float2(933.3333333,525)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(900,460)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
float pathDepth=(p.x+.5*(rayStart+rayEnd)*(-0.1343582)-900)*(1.);
float previewStrength=1.-smoothstep(0.,33.3333333,max(0.,pathDepth));
roomCover=max(roomCover,s4*(1.-s12)*(rayCoverage*previewStrength));
}
if((possible & 8)!=0 && ((curr|prev) & 2048)!=0){

        float2 slabIn=(float2(900,525)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(866.6666667,460)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
float pathDepth=(p.x+.5*(rayStart+rayEnd)*(-0.1343582)-900)*(-1.);
float previewStrength=1.-smoothstep(0.,33.3333333,max(0.,pathDepth));
roomCover=max(roomCover,s12*(1.-s4)*(rayCoverage*previewStrength));
}
if((possible & 2048)!=0 && ((curr|prev) & 8)!=0){

        float2 slabIn=(float2(967.6,525)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(934.2666667,460)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
float pathDepth=(p.x+.5*(rayStart+rayEnd)*(-0.1343582)-967.6)*(-1.);
float previewStrength=1.-smoothstep(0.,33.3333333,max(0.,pathDepth));
roomCover=max(roomCover,s4*(1.-s12)*(rayCoverage*previewStrength));
}
if((possible & 8)!=0 && ((curr|prev) & 2048)!=0){

        float2 slabIn=(float2(1000.9333333,525)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(967.6,460)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
float pathDepth=(p.x+.5*(rayStart+rayEnd)*(-0.1343582)-967.6)*(1.);
float previewStrength=1.-smoothstep(0.,33.3333333,max(0.,pathDepth));
roomCover=max(roomCover,s12*(1.-s4)*(rayCoverage*previewStrength));
}
if((possible & 2)!=0 && ((curr|prev) & 1024)!=0){

        float2 slabIn=(float2(1000.9333333,751.5)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(967.6,680)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
float pathDepth=(p.x+.5*(rayStart+rayEnd)*(-0.1343582)-967.6)*(1.);
float previewStrength=1.-smoothstep(0.,33.3333333,max(0.,pathDepth));
roomCover=max(roomCover,s11*(1.-s2)*(rayCoverage*previewStrength));
}
if((possible & 1024)!=0 && ((curr|prev) & 2)!=0){

        float2 slabIn=(float2(967.6,751.5)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(934.2666667,680)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
float pathDepth=(p.x+.5*(rayStart+rayEnd)*(-0.1343582)-967.6)*(-1.);
float previewStrength=1.-smoothstep(0.,33.3333333,max(0.,pathDepth));
roomCover=max(roomCover,s2*(1.-s11)*(rayCoverage*previewStrength));
}
if((possible & 4)!=0 && ((curr|prev) & 1024)!=0){

        float2 slabIn=(float2(967.6,680)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(900,646.6666667)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
float pathDepth=(p.y+.5*(rayStart+rayEnd)*(-0.3691461)-680)*(-1.);
float previewStrength=1.-smoothstep(0.,33.3333333,max(0.,pathDepth));
roomCover=max(roomCover,s11*(1.-s3)*(rayCoverage*previewStrength));
}
if((possible & 1024)!=0 && ((curr|prev) & 4)!=0){

        float2 slabIn=(float2(967.6,713.3333333)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(900,680)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
float pathDepth=(p.y+.5*(rayStart+rayEnd)*(-0.3691461)-680)*(1.);
float previewStrength=1.-smoothstep(0.,33.3333333,max(0.,pathDepth));
roomCover=max(roomCover,s3*(1.-s11)*(rayCoverage*previewStrength));
}
if((possible & 2048)!=0 && ((curr|prev) & 4)!=0){

        float2 slabIn=(float2(967.6,525)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(900,491.6666667)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
float pathDepth=(p.y+.5*(rayStart+rayEnd)*(-0.3691461)-525)*(-1.);
float previewStrength=1.-smoothstep(0.,33.3333333,max(0.,pathDepth));
roomCover=max(roomCover,s3*(1.-s12)*(rayCoverage*previewStrength));
}
if((possible & 4)!=0 && ((curr|prev) & 2048)!=0){

        float2 slabIn=(float2(967.6,558.3333333)-p)*float2(-7.4427909,-2.7089543);
        float2 slabOut=(float2(900,525)-p)*float2(-7.4427909,-2.7089543);
        float rayStart=max(0.,max(slabIn.x,slabIn.y));
        float rayEnd=min(Surface.z,min(slabOut.x,slabOut.y));
        float rayCoverage=smoothstep(0.,ramp,max(0.,rayEnd-rayStart));
float pathDepth=(p.y+.5*(rayStart+rayEnd)*(-0.3691461)-525)*(1.);
float previewStrength=1.-smoothstep(0.,33.3333333,max(0.,pathDepth));
roomCover=max(roomCover,s12*(1.-s3)*(rayCoverage*previewStrength));
}
}
float active=roomCover.x;
float previous=roomCover.y;
float fadeTime=(OpenPart>.5)?0.11:0.15;
float restoreTime=(OpenPart>.5)?0.157:0.214;
float amount=lerp(previous,active,saturate(HomeSightBlend*.45/(active>previous?fadeTime:restoreTime)));
float2 delta=Surface.xy-float2(EyeX,EyeY);
float front=-dot(delta,float2(.70710678,.70710678));
float side=dot(delta,float2(-.70710678,.70710678));
float screenZ=Surface.z-front*.70710678;
float silhouette=1.-smoothstep(.80,1.18,length(float2(side/66.,(screenZ-89.)/116.)));
float direct=silhouette*smoothstep(0.,22.,front)*(1.-smoothstep(500.,600.,front));
float actual=reveal*min(lerp(1.,OpenPart>.5?.33:.25,amount),lerp(1.,OpenPart>.5?.12:.05,direct));
// Share a stable screen-space dither on stacked trim/door parts so multiple layers
// do not make the same opening opaque. Resolve before the 512-column pixel pass.
float2 pixel=floor(Parameters.SvPosition.xy);
float2 a=fmod(pixel,2.), b=fmod(floor(pixel*.5),2.);
float first=2.*a.x+3.*a.y-4.*a.x*a.y;
float second=2.*b.x+3.*b.y-4.*b.x*b.y;
float threshold=(4.*first+second+.5)/16.;
return actual>=threshold?1.:0.;
#endif
