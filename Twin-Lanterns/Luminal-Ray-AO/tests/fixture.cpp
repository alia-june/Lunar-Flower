// SPDX-License-Identifier: MIT
// Host-only FX type adapters and simulated current-frame input textures.
#include <algorithm>
#include <vector>
#include <iomanip>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
static float min(float a,float b){return std::min(a,b);}
static float max(float a,float b){return std::max(a,b);}
static int min(int a,int b){return std::min(a,b);}
static int max(int a,int b){return std::max(a,b);}
static float log2(float a){return std::log2(a);}
static float tan(float a){return std::tan(a);}
static float sqrt(float a){return std::sqrt(a);}
static float clamp(float a,float b,float c){return std::clamp(a,b,c);}
static float saturate(float a){return clamp(a,0,1);}
static float step(float e,float a){return a>=e?1.f:0.f;}
static float frac(float a){return a-std::floor(a);}
static float abs(float a){return std::abs(a);}
static float floor(float a){return std::floor(a);}
struct float2{float x,y;float2(float a,float b):x(a),y(b){}};
struct float3{float x,y,z;float3(float a,float b,float c):x(a),y(b),z(c){} float3(float2 p,float c):x(p.x),y(p.y),z(c){}};
struct float4{
    float x,y,z,w,a;
    float4(float p,float q,float r,float s):x(p),y(q),z(r),w(s),a(s){}
    float4(float2 p,float r,float s):x(p.x),y(p.y),z(r),w(s),a(s){}
    float4(float3 p,float s):x(p.x),y(p.y),z(p.z),w(s),a(s){}
    float2 xy()const{return{x,y};} float3 rgb()const{return{x,y,z};}
    float3 xxx()const{return{x,x,x};} float3 yyy()const{return{y,y,y};}
    float3 zzz()const{return{z,z,z};} float3 www()const{return{w,w,w};}
};
static float4 operator-(float4 a,float b){return {a.x-b,a.y-b,a.z-b,a.w-b};}
static float4 max(float4 a,float b){return{max(a.x,b),max(a.y,b),max(a.z,b),max(a.w,b)};}
static float2 operator+(float2 a,float2 b){return{a.x+b.x,a.y+b.y};}
static float2 operator-(float2 a,float2 b){return{a.x-b.x,a.y-b.y};}
static float2 operator*(float2 a,float2 b){return{a.x*b.x,a.y*b.y};}
static float2 operator*(float2 a,float b){return{a.x*b,a.y*b};}
static float2 operator/(float2 a,float b){return{a.x/b,a.y/b};}
static float2 operator/(float2 a,float2 b){return{a.x/b.x,a.y/b.y};}
static float2 operator+(float a,float2 b){return{a+b.x,a+b.y};}
static float3 operator+(float3 a,float3 b){return{a.x+b.x,a.y+b.y,a.z+b.z};}
static float3 operator-(float3 a,float3 b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
static float3 operator/(float3 a,float b){return{a.x/b,a.y/b,a.z/b};}
static float3 cross(float3 a,float3 b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static float3 operator*(float3 a,float b){return{a.x*b,a.y*b,a.z*b};}
static float dot(float2 a,float2 b){return a.x*b.x+a.y*b.y;}
static float dot(float3 a,float3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static float length(float2 a){return std::sqrt(dot(a,a));}
static float2 normalize(float2 a){return a/length(a);}
static float length(float3 a){return std::sqrt(dot(a,a));}
static float3 normalize(float3 a){return a/length(a);}
static float2 floor(float2 a){return{floor(a.x),floor(a.y)};}
static float3 saturate(float3 a){return{saturate(a.x),saturate(a.y),saturate(a.z)};}
static float2 fixturePixel{.01f,.01f};
static float2 CAMERA_OBSCURA_PixelSize(){return fixturePixel;}
static bool LuminalRayAO_Enabled=true;
static float LuminalRayAO_OverallStrength=.30f;
static float LuminalRayAO_WeightViewGain=128.f;
static bool LuminalRayAO_SceneAware=false;
static int LuminalRayAO_View=0;
static float LuminalRayAO_Reach=24, LuminalRayAO_CueRadius=6, LuminalRayAO_RelativeBias=.00025f, LuminalRayAO_RelativeShoulder=.004f;
static float LuminalRayAO_RaySlope=.16f, LuminalRayAO_FrontBias=.000052f, LuminalRayAO_BackThickness=.0035f;
static float3 LuminalRayAO_ClayTone{.74f,.70f,.65f},LuminalRayAO_ClayShadow{.12f,.11f,.10f},LuminalRayAO_ClayBackground{.14f,.15f,.16f};
static float LuminalRayAO_ClayFov=60;
enum Scene{CLAY_SLOPE,FLAT, DARK_BLOCKER, BRIGHT_BLOCKER, SLOPE, TEXTURE_ONLY, INVALID, BLACK_FLAT, WEST_BLOCKER, LOW_DEPTH, THIN_BLOCKER, LOW_FLAT, LOW_SLOPE, BLACK_RAY, WHITE_RAY, ANGULAR_FIELD, ANGULAR_MISSING, OPPOSED_BLOCKERS, EDGE_FIELD, EDGE_RASTER, CORNER_MISSING, NARROW_SLIT, CONCORDANCE_PROFILE, SCENE_DIM_RAMP, SCENE_BRIGHT_RAMP, SCENE_NARROW_RAMP, SCENE_SPARSE_OUTLIER, SCENE_BAD_REFERENCE};
static Scene scene=FLAT;
static int depthReads=0,colorReads=0,sceneReads=0,sceneLookupReads=0;
static float2 geometryHeading{1,0},luminalHeading{0,1};
static float2 pixelOffset(float2 uv){return (uv-float2(.5f,.5f))/fixturePixel;}
static float2 unitAngle(float degrees){
    float radians=degrees*0.017453292519943295;
    return {std::cos(radians),std::sin(radians)};
}
static float angularError(float2 measured,float2 truth){
    return std::abs(std::atan2(measured.x*truth.y-measured.y*truth.x,dot(measured,truth)))*57.29577951308232;
}
static float2 decodeHeading(float4 display){return {display.x*2-1,display.y*2-1};}
// Synthetic field with independently specified depth and color orientations.
static float edgePhase=0,edgeWidth=0;
static float profileFar=.5f;
static float2 rasterShift{0,0};
static float edgeProfile(float2 p,float2 heading){
    float distance=dot(p,heading)-edgePhase;
    if(edgeWidth==0)return distance>=0?1.f:0.f;
    return clamp(.5f+distance/edgeWidth,0,1);
}
static float sampledEdge(float2 p,float2 heading){
    if(scene!=EDGE_RASTER)return edgeProfile(p,heading);
    // Model point-sampled source texels reconstructed by a linear capture sampler.
    float2 lattice=p-rasterShift;
    float2 base=floor(lattice);
    float2 fraction=lattice-base;
    float a=edgeProfile(base+rasterShift,heading);
    float b=edgeProfile(base+rasterShift+float2(1,0),heading);
    float c=edgeProfile(base+rasterShift+float2(0,1),heading);
    float d=edgeProfile(base+rasterShift+float2(1,1),heading);
    return (a*(1-fraction.x)+b*fraction.x)*(1-fraction.y)+(c*(1-fraction.x)+d*fraction.x)*fraction.y;
}
static float CAMERA_OBSCURA_LoadDepth(float2 uv){
    depthReads++;
    if(scene==INVALID)return 0;
    if(scene==CONCORDANCE_PROFILE)return pixelOffset(uv).x>3?.198f:.2f;
    if(scene==EDGE_FIELD||scene==EDGE_RASTER)return .2f-.02f*sampledEdge(pixelOffset(uv),geometryHeading);
    if(scene==CORNER_MISSING&&uv.x>.5f+fixturePixel.x*3&&uv.y>.5f+fixturePixel.y*3)return 0;
    if(scene==CORNER_MISSING)return .2f*(1-.001f*dot(pixelOffset(uv),geometryHeading));
    if(scene==NARROW_SLIT&&abs(dot(pixelOffset(uv),geometryHeading)-4.f)<.5f)return .18f;
    if(scene==OPPOSED_BLOCKERS&&abs(uv.x-.5f)>.03f)return .198f;
    if(scene==ANGULAR_MISSING&&uv.x>.5f+fixturePixel.x*3)return 0;
    if(scene==ANGULAR_FIELD||scene==ANGULAR_MISSING)return .2f*(1-.001f*dot(pixelOffset(uv),geometryHeading));
    if(scene==LOW_DEPTH)return uv.x>.53f?.0000995f:.0001f;
    if(scene==LOW_FLAT)return .0001f;
    if(scene==CLAY_SLOPE)return .2f+(uv.x-.5f)/.01f*.003f;
    if(scene==LOW_SLOPE)return .0001f+(uv.x-.5f)/.01f*.0000001f;
    if(scene==THIN_BLOCKER&&abs(uv.x-.56f)<.0002f)return .198f;
    if((scene==DARK_BLOCKER||scene==BRIGHT_BLOCKER||scene==BLACK_RAY||scene==WHITE_RAY)&&uv.x>.53f)return .198f;
    if(scene==WEST_BLOCKER&&uv.x<.47f)return .198f;
    if(scene==SLOPE)return .2f+(uv.x-.5f)/.01f*.0001f;
    return .2f;
}
static float4 cachedEvidence{0,0,0,0},cachedDirection{0,0,0,0},cachedSceneReference{0,0,0,0};
enum Sampler{CAMERA_OBSCURA_FrameColorSampler,LuminalRayAO_EvidenceSampler,LuminalRayAO_DirectionSampler,LuminalRayAO_SceneSampler};
static float4 tex2Dlod(Sampler sampler,float4 coords){
    if(sampler==LuminalRayAO_EvidenceSampler)return cachedEvidence;
    if(sampler==LuminalRayAO_DirectionSampler)return cachedDirection;
    if(sampler==LuminalRayAO_SceneSampler){sceneLookupReads++;return cachedSceneReference;}
    colorReads++;
    float value=.65f;
    if(scene==CONCORDANCE_PROFILE){
        float x=pixelOffset(coords.xy()).x;
        value=x>6.01f?profileFar:clamp(.5f+x*.045f,0,1);
    }
    if(scene==BLACK_FLAT)value=0;
    if(scene==EDGE_FIELD||scene==EDGE_RASTER)value=.2f+.6f*sampledEdge(pixelOffset(coords.xy()),luminalHeading);
    if(scene==CORNER_MISSING)value=clamp(.5f+.005f*dot(pixelOffset(coords.xy()),luminalHeading),0,1);
    if(scene==NARROW_SLIT&&abs(dot(pixelOffset(coords.xy()),luminalHeading)-4.f)<.5f)value=.8f;
    if(scene==OPPOSED_BLOCKERS&&abs(coords.x-.5f)>.03f)value=.04f;
    if((scene==DARK_BLOCKER||scene==LOW_DEPTH)&&coords.x>.53f)value=.04f;
    if(scene==THIN_BLOCKER&&abs(coords.x-.56f)<.0002f)value=.04f;
    if(scene==WEST_BLOCKER&&coords.x<.47f)value=.04f;
    if(scene==BRIGHT_BLOCKER&&coords.x>.53f)value=.95f;
    if(scene==BLACK_RAY&&coords.x>.5f)value=0;
    if(scene==WHITE_RAY&&coords.x>.5f)value=1;
    if(scene==TEXTURE_ONLY)value=clamp(coords.x,0,1);
    if(scene==SCENE_DIM_RAMP)value=.10f+.30f*clamp(coords.x,0,1);
    if(scene==SCENE_BRIGHT_RAMP)value=.35f+.55f*clamp(coords.x,0,1);
    if(scene==SCENE_NARROW_RAMP)value=.49f+.001f*clamp(coords.x,0,1);
    if(scene==SCENE_SPARSE_OUTLIER)value=coords.x<.032f&&coords.y<.032f?1.f:.25f;
    if(scene==SCENE_BAD_REFERENCE)value=std::numeric_limits<float>::quiet_NaN();
    if(scene==ANGULAR_FIELD||scene==ANGULAR_MISSING)value=clamp(.5f+.005f*dot(pixelOffset(coords.xy()),luminalHeading),0,1);
    return {value,value,value,.7f};
}
#include "LUNAR_FLOWER_LuminalRayMath.fxh"
// Host-only witness stream copied from each actual admitted march sample.
struct Observation{float light,weight,distance,block;};
static std::vector<Observation> observations;
static void witnessObservation(float light,float weight,float distance,float block){
    observations.push_back({light,weight,distance,block});
}
#include "extracted.hpp"
static int checks=0;
static void check(bool pass,const char* label){checks++;if(!pass)throw std::runtime_error(label);}
static bool close(float a,float b,float tolerance=1e-5f){return abs(a-b)<=tolerance;}
static float4 run(Scene s,int view=0,float2 uv=float2(.5f,.5f)){
    scene=s;LuminalRayAO_View=view;depthReads=0;colorReads=0;sceneReads=0;sceneLookupReads=0;observations.clear();
    float4 position{0,0,0,1};
    cachedSceneReference=LuminalRayAO_SceneReferencePS(position,float2(.5f,.5f));
    sceneReads=colorReads;
    colorReads=0; // Count the reference separately from the original ray/display reads.
    check(sceneReads<=1024,"bounded global reference sample count");
    LuminalRayAO_TracePS(position,uv,cachedEvidence,cachedDirection);
    int budget=(view==35||view==36)?27:23;
    check(depthReads<=budget,"one march plus local probes and receiver");
    return LuminalRayAO_DisplayPS(position,uv);
}
int main(){
    check(LuminalRayLight(0,0)==-1,"unavailable ray sentinel");
    check(LuminalRayLight(0,1)==0,"valid black ray");
    check(close(LuminalRayLight(.75f,1),.75f),"brightness is unscaled mean");
    check(close(LuminalRayLight(.075f,.1f),.75f),"support does not scale brightness");
    check(LuminalRayShadowFade(-1)==0,"unknown ray has no fade");
    check(LuminalRayShadowFade(0)==1,"black ray is full shadow");
    check(LuminalRayShadowFade(1)==0,"white ray is full highlight");
    check(close(LuminalRayShadowFade(.75f),.25f),"75 percent ray brightness gives 25 percent shadow");
    // Exercise the actual new preset default before the full-strength regression.
    auto defaultBlack=run(BLACK_RAY);
    check(close(defaultBlack.x,.65f*.70f)&&cachedEvidence.z==0,"default strength retains seventy percent of source for black ray");
    LuminalRayAO_OverallStrength=1;
    auto flat=run(FLAT);check(close(flat.x,.65f)&&cachedEvidence.z==-1&&cachedDirection.w==0,"flat surface early bypass");
    auto dark=run(DARK_BLOCKER);float darkBrightness=cachedEvidence.z;float darkBlock=cachedEvidence.y;
    check(darkBrightness>=0&&darkBrightness<1&&close(dark.x,.65f*darkBrightness)&&close(dark.a,.7f),"direct source fade");
    check(cachedDirection.x>.9f&&cachedDirection.w>.5f&&darkBlock>0,"east obstruction and ray");
    auto bright=run(BRIGHT_BLOCKER);check(bright.x>dark.x&&cachedEvidence.z>darkBrightness&&cachedEvidence.y>0,"bright obstruction raises highlight");
    auto low=run(LOW_DEPTH);float lowGap=cachedEvidence.y;
    check(low.x<.65f&&lowGap>0,"low normalized depth geometry produces visible output");
    auto thin=run(THIN_BLOCKER);check(thin.x<.65f&&cachedEvidence.y>0,"thin cue intersection receives an anchored march sample");
    auto lowFlat=run(LOW_FLAT);check(close(lowFlat.x,.65f)&&cachedEvidence.z==-1,"low-depth flat plane stays unchanged");
    auto texture=run(TEXTURE_ONLY);check(cachedEvidence.y==0&&cachedEvidence.z>=0&&texture.x<.5f&&close(texture.x,.5f*cachedEvidence.z),"valid light ray shades without geometric obstruction");
    auto lowSlope=run(LOW_SLOPE);check(cachedEvidence.y<1e-5f&&close(lowSlope.x,.65f*(1-LuminalRayShadowFade(cachedEvidence.z))),"low-depth smooth slope has no obstruction and derives fade from ray");
    auto cueGap=run(LOW_DEPTH,12);check(cueGap.x>.1f,"raw depth cue shows shallow geometry");
    auto rawMarchGap=run(LOW_DEPTH,13);check(rawMarchGap.x>.1f,"raw march gap before admission");
    auto depthLog=run(LOW_DEPTH,14);check(depthLog.x>0&&depthLog.x<1,"log depth is visible");
    auto cueAdmission=run(LOW_DEPTH,15);check(cueAdmission.x>0,"relative cue admission diagnostic");
    auto west=run(WEST_BLOCKER);check(close(west.x,.65f*cachedEvidence.z)&&cachedDirection.x<-.9f,"west obstruction changes direction");
    auto slope=run(SLOPE);check(cachedEvidence.y<1e-5f&&close(slope.x,.65f*(1-LuminalRayShadowFade(cachedEvidence.z))),"smooth plane shading matches ray evidence");
    auto invalid=run(INVALID);check(close(invalid.x,.65f)&&cachedDirection.z==0&&cachedEvidence.z==-1,"missing depth preserves source");
    auto black=run(BLACK_RAY);check(close(black.x,0)&&cachedEvidence.z==0,"zero light reaches black shadow endpoint");
    auto white=run(WHITE_RAY);check(close(white.x,.65f)&&cachedEvidence.z==1,"full light preserves highlight endpoint");
    auto magenta=run(INVALID,11);check(magenta.x==1&&magenta.y==0&&magenta.z==1&&depthReads==0,"forced output proves technique path");
    auto badDepth=run(INVALID,9);check(badDepth.x==0,"depth validity is black when unavailable");
    auto goodDepth=run(FLAT,9);check(goodDepth.x==1,"depth validity is white when available");
    auto active=run(DARK_BLOCKER,10);check(active.x==1&&depthReads<=5,"active-ray view skips actual march");
    auto inactive=run(FLAT,10);check(inactive.x==0,"flat active-ray diagnostic");
    auto shadeView=run(DARK_BLOCKER,2);check(close(shadeView.x,1-darkBrightness),"applied shadow is exact brightness complement");
    auto brightnessView=run(DARK_BLOCKER,5);check(close(brightnessView.x,darkBrightness)&&close(brightnessView.x+shadeView.x,1),"brightness and shadow sum to one");
    auto blackValid=run(BLACK_RAY,18);check(blackValid.x==1,"valid black ray distinguishable");
    auto unknown=run(FLAT,18);check(unknown.x==0,"unavailable ray diagnostic");
    auto source=run(DARK_BLOCKER,1);check(close(source.x,.65f)&&depthReads==0,"source diagnostic bypass");
    LuminalRayAO_Enabled=false;auto disabled=run(DARK_BLOCKER);check(close(disabled.x,.65f)&&depthReads==0,"disabled bypass");LuminalRayAO_Enabled=true;
    auto clayFlat=run(FLAT,16);auto clayBlack=run(BLACK_FLAT,16);
    check(close(clayFlat.x,.74f)&&close(clayFlat.y,.70f)&&close(clayFlat.z,.65f)&&close(clayBlack.x,.74f),"unknown ray leaves plain clay highlight");
    check(close(clayFlat.a,.7f),"clay preserves alpha");
    auto clayDark=run(DARK_BLOCKER,16);auto clayBright=run(BRIGHT_BLOCKER,16);
    check(close(clayDark.x,.74f*darkBrightness+.12f*(1-darkBrightness))&&clayBright.x>clayDark.x,"clay uses direct endpoint fade");
    auto clayShadow=run(BLACK_RAY,16);check(close(clayShadow.x,.12f)&&close(clayShadow.y,.11f)&&close(clayShadow.z,.10f),"clay reaches exact shadow endpoint");
    auto clayLight=run(WHITE_RAY,16);check(close(clayLight.x,.74f),"clay reaches exact highlight endpoint");
    auto clayInvalid=run(INVALID,16);check(close(clayInvalid.x,.14f)&&close(clayInvalid.y,.15f)&&close(clayInvalid.z,.16f),"invalid depth neutral clay backdrop");
    LuminalRayAO_Enabled=false;
    auto clayNoAO=run(DARK_BLOCKER,16);check(close(clayNoAO.x,.74f)&&depthReads<=2,"disabled clay avoids march and normal taps");
    LuminalRayAO_Enabled=true;
    auto formFlat=run(FLAT,17);check(depthReads<=6,"form study runs no march");
    auto formSlope=run(CLAY_SLOPE,17);check(abs(formSlope.x-formFlat.x)>.02f,"clay form study reconstructs tilt");
    auto formBlack=run(BLACK_FLAT,17);check(close(formBlack.x,formFlat.x),"studio study ignores captured color");
    // Compare the same ray and direction at a range of composite settings.
    for(float overall : {0.f,.1f,.25f,.30f,.5f,.75f,1.f,2.f,-1.f}){
        LuminalRayAO_OverallStrength=overall;
        float strength=saturate(overall);
        auto mixed=run(DARK_BLOCKER);
        check(close(mixed.x,.65f*(1-strength*(1-darkBrightness)))&&close(mixed.a,.7f),"overall strength interpolates source output");
        if(overall<=0)check(depthReads==0,"zero strength final skips march");
        else check(close(cachedEvidence.z,darkBrightness)&&close(cachedEvidence.y,darkBlock)&&cachedDirection.x>.9f,"overall strength does not alter ray evidence");
        auto raw=run(DARK_BLOCKER,3);
        check(close(raw.x,1-darkBrightness),"raw shadow invariant under overall strength");
        auto lum=run(DARK_BLOCKER,5);
        check(close(lum.x,darkBrightness),"brightness invariant under overall strength");
        auto applied=run(DARK_BLOCKER,2);
        check(close(applied.x,strength*(1-darkBrightness)),"applied shadow follows overall strength");
        auto clay=run(DARK_BLOCKER,16);
        check(close(clay.x,.74f+(.12f-.74f)*strength*(1-darkBrightness)),"overall strength interpolates clay output");
        if(overall<=0)check(depthReads<=2,"zero strength clay skips march");
        auto backdrop=run(INVALID,16);
        check(close(backdrop.x,.14f),"clay background invariant under overall strength");
        auto form=run(CLAY_SLOPE,17);
        check(close(form.x,formSlope.x),"form diagnostic invariant under overall strength");
        auto unavailable=run(FLAT);
        check(close(unavailable.x,.65f),"unavailable ray independent of overall strength");
    }
    LuminalRayAO_OverallStrength=1;
    // Separate analytic truth for each field; no assumed concordance between them.
    float worstDepthAngle=0,worstLightAngle=0,worstLegacyAngle=0;
    int angularCases=0;
    for(float2 aspect : {float2(.01f,.01f),float2(.005f,.01f),float2(.01f,.005f)}){
        fixturePixel=aspect;
        for(int deg=0;deg<360;deg++){
            geometryHeading=unitAngle((float)deg);
            luminalHeading=unitAngle((float)((deg*137)%360)+.25f);
            auto geometry=run(ANGULAR_FIELD,20);
            check(depthReads==5&&geometry.z==1&&cachedEvidence.w==1,"depth angle diagnostic uses only local probes");
            float geomError=angularError(decodeHeading(geometry),geometryHeading);
            check(geomError<.005f,"depth gradient heading matches analytic truth");
            worstDepthAngle=max(worstDepthAngle,geomError);
            auto light=run(ANGULAR_FIELD,21);
            check(depthReads==5&&light.z==1&&cachedEvidence.w==1,"luminance angle diagnostic uses only local probes");
            float lightError=angularError(decodeHeading(light),luminalHeading);
            check(lightError<.005f,"luminance gradient heading matches independent analytic truth");
            worstLightAngle=max(worstLightAngle,lightError);
            auto heading=run(ANGULAR_FIELD,19);
            check(depthReads==5&&heading.z==1,"selected heading diagnostic no march");
            float legacyError=angularError(decodeHeading(heading),geometryHeading);
            check(legacyError<=45.001f,"legacy cardinal selector angular bound for ideal gradient");
            worstLegacyAngle=max(worstLegacyAngle,legacyError);
            auto geomMagnitude=run(ANGULAR_FIELD,22);
            check(close(geomMagnitude.x,.1f,.00002f),"depth magnitude in relative depth per pixel");
            auto lightMagnitude=run(ANGULAR_FIELD,23);
            check(close(lightMagnitude.x,.5f,.00002f),"luminance magnitude per pixel");
            auto neighborhoodDepth=run(ANGULAR_FIELD,24);
            check(depthReads==9&&neighborhoodDepth.z==1,"neighborhood depth uses nine local depth reads");
            check(angularError(decodeHeading(neighborhoodDepth),geometryHeading)<.005f,"neighborhood depth ramp preserves angle");
            auto neighborhoodLight=run(ANGULAR_FIELD,25);
            check(depthReads==9&&neighborhoodLight.z==1,"neighborhood light uses nine local depth reads");
            check(angularError(decodeHeading(neighborhoodLight),luminalHeading)<.005f,"neighborhood luminance ramp preserves angle");
            auto neighborhoodDepthMagnitude=run(ANGULAR_FIELD,26);
            check(close(neighborhoodDepthMagnitude.x,.1f,.00002f),"neighborhood depth ramp preserves magnitude");
            auto neighborhoodLightMagnitude=run(ANGULAR_FIELD,27);
            check(close(neighborhoodLightMagnitude.x,.5f,.00002f),"neighborhood luminance ramp preserves magnitude");
            angularCases++;
        }
    }
    fixturePixel={.01f,.01f};
    auto missingDepthAngle=run(ANGULAR_MISSING,20);
    check(missingDepthAngle.z==0&&cachedEvidence.w==0,"incomplete cross cannot assert geometry heading");
    auto missingLightAngle=run(ANGULAR_MISSING,21);
    check(missingLightAngle.z==0&&cachedEvidence.w==0,"incomplete cross cannot assert luminance heading");
    auto flatDepthAngle=run(FLAT,20);
    check(flatDepthAngle.z==0&&cachedEvidence.w==0,"flat depth has no angular heading");
    auto flatLightAngle=run(FLAT,21);
    check(flatLightAngle.z==0&&cachedEvidence.w==0,"flat luminance has no angular heading");
    auto invalidAngle=run(INVALID,20);
    check(invalidAngle.z==0,"invalid depth has no angular heading");
    // Same geometry, different source brightness: distinct observations, no universal relation.
    auto darkDepthHeading=run(DARK_BLOCKER,20);
    auto darkLightHeading=run(DARK_BLOCKER,21);
    auto brightDepthHeading=run(BRIGHT_BLOCKER,20);
    auto brightLightHeading=run(BRIGHT_BLOCKER,21);
    check(darkDepthHeading.x>.99f&&brightDepthHeading.x>.99f,"depth heading independent of source brightness");
    check(darkLightHeading.x<.01f&&brightLightHeading.x>.99f,"luminance heading can agree or oppose independently");
    auto opposing=run(OPPOSED_BLOCKERS,20);
    check(opposing.z==0&&cachedEvidence.w==0,"opposing geometry cancels gradient without proving absence");
    auto opposingRay=run(OPPOSED_BLOCKERS,19);
    check(opposingRay.z==1,"opposed occluders still admit legacy cardinal ray");
    auto luminalOnly=run(TEXTURE_ONLY,21);
    auto geomOnly=run(TEXTURE_ONLY,20);
    check(luminalOnly.z==1&&luminalOnly.x>.99f&&geomOnly.z==0,"luminance heading may exist with no depth gradient");
    auto blackHeading=run(BLACK_RAY,19);
    check(blackHeading.z==1&&blackHeading.x>.99f,"selected heading independent of black ray intensity");
    // Complete-cross and complete-neighborhood support differ by design.
    auto cornerCross=run(CORNER_MISSING,20);
    auto cornerNeighborhood=run(CORNER_MISSING,24);
    check(cornerCross.z==1&&cornerNeighborhood.z==0,"missing corner invalidates neighborhood but not cross");
    auto cornerLight=run(CORNER_MISSING,25);
    check(cornerLight.z==0,"missing corner invalidates luminal neighborhood");
    check(run(FLAT,24).z==0&&run(FLAT,25).z==0,"uniform neighborhood is unresolved");
    check(run(INVALID,24).z==0,"invalid receiver rejects neighborhood");
    // No universal edge-normal assertion for a narrow feature or opposed blockers.
    auto opposingNeighborhood=run(OPPOSED_BLOCKERS,24);
    check(opposingNeighborhood.z==0,"symmetric geometry cancels neighborhood direction");
    // A narrow feature at x=4 can lie between all radius-six cardinal and corner samples.
    geometryHeading={1,0};luminalHeading={1,0};
    check(run(NARROW_SLIT,20).z==0&&run(NARROW_SLIT,24).z==0,"narrow feature can escape both derivative footprints");
    check(run(ANGULAR_FIELD,24,float2(.02f,.5f)).z==0,"offscreen neighborhood rejects heading");
    // Controlled boundary trials: measure both estimators independently against known field direction.
    struct AngularStats {
        int total=0,crossValid=0,localValid=0,matched=0;
        double crossSum=0,localSum=0,matchedCross=0,matchedLocal=0;
        float crossMax=0,localMax=0;
        void observe(float4 cross,float4 local,float2 truth){
            total++;
            float a=0,b=0;
            if(cross.z>.5f){crossValid++;a=angularError(decodeHeading(cross),truth);crossSum+=a;crossMax=max(crossMax,a);}
            if(local.z>.5f){localValid++;b=angularError(decodeHeading(local),truth);localSum+=b;localMax=max(localMax,b);}
            if(cross.z>.5f&&local.z>.5f){matched++;matchedCross+=a;matchedLocal+=b;}
        }
        void report(const char* name) const{
            std::cout<<"\""<<name<<"\":{\"cases\":"<<total<<",\"cross_valid\":"<<crossValid<<",\"neighborhood_valid\":"<<localValid
                <<",\"matched\":"<<matched<<",\"cross_mean_deg\":"<<crossSum/max(crossValid,1)
                <<",\"neighborhood_mean_deg\":"<<localSum/max(localValid,1)<<",\"matched_cross_mean_deg\":"<<matchedCross/max(matched,1)
                <<",\"matched_neighborhood_mean_deg\":"<<matchedLocal/max(matched,1)<<",\"cross_max_deg\":"<<crossMax<<",\"neighborhood_max_deg\":"<<localMax<<"}";
        }
    };
    AngularStats depthHard,lightHard,depthSoft,lightSoft,depthRaster,lightRaster;
    for(int study=0;study<3;study++){
        edgeWidth=study==1?3.f:0.f;
        auto &depthStats=study==0?depthHard:(study==1?depthSoft:depthRaster);
        auto &lightStats=study==0?lightHard:(study==1?lightSoft:lightRaster);
        Scene edgeScene=study==2?EDGE_RASTER:EDGE_FIELD;
        for(float radius : {2.f,6.f,12.f}){
            LuminalRayAO_CueRadius=radius;
            for(float phaseFactor : {0.f,.1f,.25f,.5f,.75f,1.f,1.2f}){
                edgePhase=radius*phaseFactor;
                for(int deg=0;deg<360;deg++){
                    geometryHeading=unitAngle(deg+.25f);
                    luminalHeading=unitAngle((deg*137)%360+.25f);
                    // Independent subpixel phases of the discretized test image.
                    rasterShift={((deg*13)%17)/17.f,((deg*19)%23)/23.f};
                    auto depthCross=run(edgeScene,20);
                    auto depthLocal=run(edgeScene,24);
                    depthStats.observe(depthCross,depthLocal,geometryHeading);
                    auto lightCross=run(edgeScene,21);
                    auto lightLocal=run(edgeScene,25);
                    lightStats.observe(lightCross,lightLocal,luminalHeading);
                }
            }
        }
        check(depthStats.matched>0&&lightStats.matched>0,"stress study has matched observations");
    }
    LuminalRayAO_CueRadius=6;
    check(depthHard.matchedLocal<depthHard.matchedCross&&lightHard.matchedLocal<lightHard.matchedCross,"hard edge matched mean improves");
    // Compare small raster-phase displacements at fixed underlying heading and edge offset.
    struct DriftStats{
        int candidates=0,matched=0;
        double crossSum=0,neighborhoodSum=0;
        float crossMax=0,neighborhoodMax=0;
        void observe(float4 a,float4 b,float4 c,float4 d){
            candidates++;
            if(a.z==1&&b.z==1&&c.z==1&&d.z==1){
                matched++;
                float cross=angularError(decodeHeading(a),decodeHeading(b));
                float neighborhood=angularError(decodeHeading(c),decodeHeading(d));
                crossSum+=cross;neighborhoodSum+=neighborhood;
                crossMax=max(crossMax,cross);neighborhoodMax=max(neighborhoodMax,neighborhood);
            }
        }
        void report(const char* name)const{
            std::cout<<"\""<<name<<"\":{\"candidate_pairs\":"<<candidates<<",\"matched_pairs\":"<<matched
                <<",\"cross_mean_drift_deg\":"<<crossSum/max(matched,1)<<",\"neighborhood_mean_drift_deg\":"<<neighborhoodSum/max(matched,1)
                <<",\"cross_max_drift_deg\":"<<crossMax<<",\"neighborhood_max_drift_deg\":"<<neighborhoodMax<<"}";
        }
    };
    DriftStats depthDrift,lightDrift;
    edgeWidth=0;
    for(float radius : {2.f,6.f,12.f}){
        LuminalRayAO_CueRadius=radius;
        for(float phaseFactor : {.1f,.5f,.85f}){
            edgePhase=radius*phaseFactor;
            for(int deg=0;deg<360;deg+=3){
                geometryHeading=unitAngle(deg+.25f);
                luminalHeading=unitAngle((deg*137)%360+.25f);
                rasterShift={0,0};
                auto dc=run(EDGE_RASTER,20);auto dn=run(EDGE_RASTER,24);
                auto lc=run(EDGE_RASTER,21);auto ln=run(EDGE_RASTER,25);
                for(float2 shift : {float2(.25f,.25f),float2(.5f,.5f),float2(.75f,.75f),float2(.9f,.1f)}){
                    rasterShift=shift;
                    auto shiftedDC=run(EDGE_RASTER,20);auto shiftedDN=run(EDGE_RASTER,24);
                    auto shiftedLC=run(EDGE_RASTER,21);auto shiftedLN=run(EDGE_RASTER,25);
                    depthDrift.observe(dc,shiftedDC,dn,shiftedDN);
                    lightDrift.observe(lc,shiftedLC,ln,shiftedLN);
                }
            }
        }
    }
    LuminalRayAO_CueRadius=6;
    check(depthDrift.matched>0&&lightDrift.matched>0,"raster drift study has matched pairs");
    // Do not claim a universal bound or prefer the neighborhood in the final shader.
    // Concordance instrumentation: actual trace/display path, not post-hoc pixel analysis.
    LuminalRayAO_OverallStrength=.30f;
    fixturePixel={.01f,.01f};
    LuminalRayAO_CueRadius=6;
    geometryHeading={1,0};luminalHeading={1,0};
    auto metric=[](Scene sample,int view){
        auto display=run(sample,view);
        check(display.z==(cachedEvidence.w>.5f?1.f:0.f),"diagnostic validity visible");
        if(cachedEvidence.w>.5f){
            float expected=view>=34?.5f+.5f*cachedEvidence.x/(1+abs(cachedEvidence.x)):saturate(cachedEvidence.x);
            if(view==30){
                float gain=clamp(LuminalRayAO_WeightViewGain,1,512);
                // Independent expected representation: odds are multiplied by gain.
                expected=expected==1?1:expected/(expected+(1-expected)/gain);
            }
            check(close(display.x,expected)&&close(display.y,expected),"diagnostic metric display encoding");
        }
        return cachedEvidence;
    };
    // A local affine luminance field predicts the weighted observed contrast on a single ray.
    auto flatContrast=metric(TEXTURE_ONLY,34);
    auto flatDistance=metric(TEXTURE_ONLY,28);
    auto flatSpread=metric(TEXTURE_ONLY,29);
    auto flatWeight=metric(TEXTURE_ONLY,30);
    auto flatPrediction=metric(TEXTURE_ONLY,35);
    auto flatResidual=metric(TEXTURE_ONLY,36);
    check(flatDistance.w==1&&flatDistance.x>0&&flatDistance.x<=1,"admitted distance normalized by reach");
    check(flatSpread.w==1&&flatSpread.x>=0&&flatSpread.x<=.5f,"weighted distance dispersion");
    check(flatWeight.w==1&&flatWeight.x>0&&flatWeight.x<=1,"admitted weight normalized by sample schedule");
    // Display-only visibility: raw admitted weight, ray stream, and old views remain unchanged.
    auto rawWeightPayload=flatWeight;
    float lastVisibility=-1.f;
    for(float gain:{0.f,1.f,2.f,16.f,64.f,128.f,512.f,1024.f}){
        LuminalRayAO_WeightViewGain=gain;
        auto visibility=run(TEXTURE_ONLY,30);
        check(close(cachedEvidence.x,rawWeightPayload.x)&&cachedEvidence.w==rawWeightPayload.w,"gain does not alter admitted weight");
        check(visibility.x>=lastVisibility&&visibility.z==1,"weight visibility monotone with gain and valid");
        if(gain<=1)check(close(visibility.x,rawWeightPayload.x),"unit gain restores raw weight visibility");
        if(gain==128)check(visibility.x>.4f&&visibility.x<.6f,"default gain exposes weak admitted weight");
        if(gain>512)check(close(visibility.x,lastVisibility),"gain clamped at max");
        lastVisibility=visibility.x;
        check(run(FLAT,30).z==0&&cachedEvidence.w==0,"gain never illuminates missing observation");
    }
    // Test exact zero and one, and ordered response with arbitrary valid stored weights.
    LuminalRayAO_View=30;LuminalRayAO_WeightViewGain=128.f;
    float prior=-1;
    for(int i=0;i<=1000;i++){
        float weight=i/1000.f;
        cachedEvidence=float4(weight,0,0,1);
        auto visibility=LuminalRayAO_DisplayPS(float4(0,0,0,1),float2(.5f,.5f));
        check(visibility.x>=prior&&visibility.x<=1.000001f&&visibility.z==1,"weight curve preserves ordered range");
        if(i==0||i==1000)check(close(visibility.x,weight),"valid weight endpoints remain exact");
        prior=visibility.x;
    }
    LuminalRayAO_WeightViewGain=128.f;

    check(flatContrast.w==1&&close(flatContrast.x,flatDistance.x*LuminalRayAO_Reach*.01f,2e-5f),"affine observed contrast from admitted mean distance");
    check(flatPrediction.w==1&&close(flatPrediction.x,flatContrast.x,2e-5f),"affine prediction matches observed contrast");
    check(flatResidual.w==1&&close(flatResidual.x,0,2e-5f),"affine residual vanishes");
    check(metric(TEXTURE_ONLY,31).w==0,"absent blocker category is not black brightness");
    auto flatNonblocker=metric(TEXTURE_ONLY,32);
    check(flatNonblocker.w==1&&close(flatNonblocker.x,.5f+flatContrast.x),"flat observations are nonblocker category");
    auto flatShare=metric(TEXTURE_ONLY,33);
    check(flatShare.w==1&&flatShare.x==0,"zero blocker share is valid");
    check(metric(BLACK_RAY,31).w==1&&cachedEvidence.x==0,"valid black blocker brightness");
    check(metric(WHITE_RAY,31).w==1&&close(cachedEvidence.x,1),"valid white blocker brightness");
    for(Scene sample:{DARK_BLOCKER,BRIGHT_BLOCKER,BLACK_RAY,WHITE_RAY,OPPOSED_BLOCKERS,TEXTURE_ONLY,SLOPE,THIN_BLOCKER,LOW_DEPTH}){
        run(sample,0); float total=cachedEvidence.z;
        auto blocked=metric(sample,31);
        auto nonblocked=metric(sample,32);
        auto share=metric(sample,33);
        if(total>=0){
            check(share.w==1&&share.x>=0&&share.x<=1,"partition share admitted");
            if(blocked.w==1&&nonblocked.w==1)
                check(close(total,blocked.x*share.x+nonblocked.x*(1-share.x),3e-5f),"partition reconstructs total brightness");
            else if(blocked.w==1)check(close(total,blocked.x,3e-5f),"blocker-only reconstructs total brightness");
            else if(nonblocked.w==1)check(close(total,nonblocked.x,3e-5f),"nonblocker-only reconstructs total brightness");
            else check(false,"observed ray retains at least one partition in controlled scenes");
        }
    }
    for(int view=28;view<=36;view++){
        check(metric(FLAT,view).w==0,"no ray is not a metric");
        check(metric(INVALID,view).w==0,"invalid receiver is not a metric");
    }
    // A selected ray with depth coverage can still have no admitted light.
    LuminalRayAO_RaySlope=1;
    LuminalRayAO_FrontBias=0;
    LuminalRayAO_BackThickness=0;
    run(TEXTURE_ONLY,18);
    check(cachedDirection.w==1&&cachedEvidence.w>0&&cachedEvidence.z<0,"active ray with coverage but no admitted light");
    for(int view=28;view<=36;view++)check(metric(TEXTURE_ONLY,view).w==0,"no admitted weight establishes no metric");
    LuminalRayAO_RaySlope=.16f;
    LuminalRayAO_FrontBias=.000052f;
    LuminalRayAO_BackThickness=.0035f;
    // Missing neighborhood rejects its prediction, not independently valid march contrast.
    geometryHeading={1,0};luminalHeading={0,1};
    check(metric(CORNER_MISSING,34).w==1,"incomplete neighborhood retains ray contrast");
    check(metric(CORNER_MISSING,35).w==0&&metric(CORNER_MISSING,36).w==0,"incomplete neighborhood rejects affine concordance");
    auto constantPrediction=metric(SLOPE,35);
    check(constantPrediction.w==1&&close(constantPrediction.x,0),"complete zero derivative predicts zero contrast");
    // Identical geometric/luminal local headings, different admitted continuation along the ray.
    profileFar=0;
    auto darkContinuation=metric(CONCORDANCE_PROFILE,34);
    auto darkPrediction=metric(CONCORDANCE_PROFILE,35);
    auto darkResidual=metric(CONCORDANCE_PROFILE,36);
    profileFar=1;
    auto brightContinuation=metric(CONCORDANCE_PROFILE,34);
    auto brightPrediction=metric(CONCORDANCE_PROFILE,35);
    auto brightResidual=metric(CONCORDANCE_PROFILE,36);
    check(darkContinuation.w==1&&brightContinuation.w==1&&darkContinuation.x<0&&brightContinuation.x>0,"continuation reverses observed contrast");
    check(close(darkPrediction.x,brightPrediction.x)&&darkPrediction.w==1&&brightPrediction.w==1,"same local field and weights preserve affine prediction");
    check(darkResidual.w==1&&brightResidual.w==1&&close(darkResidual.x,darkContinuation.x-darkPrediction.x)&&close(brightResidual.x,brightContinuation.x-brightPrediction.x),"signed residual preserves scale conflict");
    // Overall strength and the shading switch never affect diagnostic metrics.
    auto originalDiagnostic=metric(CONCORDANCE_PROFILE,36);
    LuminalRayAO_OverallStrength=0;LuminalRayAO_Enabled=false;
    auto disabledDiagnostic=metric(CONCORDANCE_PROFILE,36);
    check(close(originalDiagnostic.x,disabledDiagnostic.x)&&originalDiagnostic.w==disabledDiagnostic.w,"concordance is independent of overall mix and enable");
    LuminalRayAO_Enabled=true;LuminalRayAO_OverallStrength=.30f;
    // Independently reduce the exact admitted stream in double precision.
    // The witness observes the shader's samples/weights; this tests accumulation and admission, not the physical model.
    std::mt19937 concordanceRng(27027);
    std::uniform_real_distribution<float> measure01(0,1);
    const Scene corpus[]={DARK_BLOCKER,BRIGHT_BLOCKER,BLACK_RAY,WHITE_RAY,TEXTURE_ONLY,SLOPE,THIN_BLOCKER,LOW_DEPTH,OPPOSED_BLOCKERS,ANGULAR_FIELD,CONCORDANCE_PROFILE,FLAT,INVALID};
    int witnessCases=0;
    double maxWitnessError=0;
    for(int trial=0;trial<1500;trial++){
        Scene sample=corpus[trial%(sizeof(corpus)/sizeof(corpus[0]))];
        LuminalRayAO_Reach=4+28*measure01(concordanceRng);
        LuminalRayAO_CueRadius=2+10*measure01(concordanceRng);
        profileFar=measure01(concordanceRng);
        geometryHeading=unitAngle(360*measure01(concordanceRng));
        luminalHeading=unitAngle(360*measure01(concordanceRng));
        float2 position{.5f,.5f};
        for(int view=28;view<=33;view++){
            run(sample,view,position);
            check(observations.size()<=16,"at most sixteen admitted observations");
            double mass=0,distanceMass=0,blockedMass=0,blockedLight=0,nonblockedMass=0,nonblockedLight=0;
            for(const auto& observation:observations){
                double weight=observation.weight;
                double distance=static_cast<double>(observation.distance)/LuminalRayAO_Reach;
                mass+=weight;distanceMass+=weight*distance;
                if(observation.block>0){blockedMass+=weight;blockedLight+=weight*observation.light;}
                else{nonblockedMass+=weight;nonblockedLight+=weight*observation.light;}
            }
            bool expectedValid=mass>1e-6;
            double expected=0;
            if(expectedValid){
                double mean=distanceMass/mass;
                double variance=0;
                for(const auto& observation:observations){
                    double delta=static_cast<double>(observation.distance)/LuminalRayAO_Reach-mean;
                    variance+=observation.weight*delta*delta;
                }
                if(view==28)expected=mean;
                if(view==29)expected=std::sqrt(variance/mass);
                if(view==30)expected=mass/16;
                if(view==31){expectedValid=blockedMass>1e-6;if(expectedValid)expected=blockedLight/blockedMass;}
                if(view==32){expectedValid=nonblockedMass>1e-6;if(expectedValid)expected=nonblockedLight/nonblockedMass;}
                if(view==33)expected=blockedMass/mass;
            }
            check((cachedEvidence.w>.5f)==expectedValid,"witness reduction validity matches exact admitted stream");
            if(expectedValid){
                double error=std::abs(expected-cachedEvidence.x);
                maxWitnessError=std::max(maxWitnessError,error);
                // Host precision only; GPU storage is not simulated.
                check(error<0.00002,"witness reduction matches raw diagnostic metric");
            }
            witnessCases++;
        }
    }
    LuminalRayAO_Reach=24;LuminalRayAO_CueRadius=6;
    // Scene awareness is optional, uses the receiver's position in the global tonal range,
    // and modifies the applied fade only. Its reference is captured before the march.
    fixturePixel={.01f,.01f};
    LuminalRayAO_OverallStrength=.3f;
    LuminalRayAO_SceneAware=false;
    auto priorFinal=run(TEXTURE_ONLY,0,float2(.2f,.5f));
    float4 priorEvidence=cachedEvidence,priorDirection=cachedDirection;
    check(sceneReads==0&&sceneLookupReads==0,"scene-aware off skips reference and lookup");
    auto referenceDisplay=run(TEXTURE_ONLY,39);
    check(sceneReads==1024&&depthReads==0&&observations.empty(),"scene reference diagnostics no ray");
    check(cachedSceneReference.w==1&&close(cachedSceneReference.x,.015625f)&&close(cachedSceneReference.y,.5f)&&close(cachedSceneReference.z,.984375f),"scene grid spans current captured ramp");
    check(close(referenceDisplay.x,cachedSceneReference.x)&&close(referenceDisplay.y,cachedSceneReference.y)&&close(referenceDisplay.z,cachedSceneReference.z),"scene reference display channels");
    // Relative guidance must be invariant for affine luminance transforms of the same scene.
    float maxSceneInvarianceError=0;
    for(int i=0;i<=100;i++){
        float2 uv{i/100.f,.5f};
        auto referenceRank=run(TEXTURE_ONLY,37,uv);
        auto originalGuide=run(TEXTURE_ONLY,38,uv);
        for(Scene ramp:{SCENE_DIM_RAMP,SCENE_BRIGHT_RAMP}){
            auto relativeRank=run(ramp,37,uv);
            auto guide=run(ramp,38,uv);
            float error=abs(guide.x-originalGuide.x);
            maxSceneInvarianceError=max(maxSceneInvarianceError,error);
            check(close(relativeRank.x,referenceRank.x,3e-5f)&&error<3e-5f,"relative tonal guidance affine invariant");
            check(sceneReads==1024&&depthReads==0&&observations.empty(),"scene inspection does not traverse");
        }
        check(originalGuide.z==1&&originalGuide.x>=0&&originalGuide.x<=1,"guidance resolved and bounded");
    }
    check(run(TEXTURE_ONLY,38,float2(0,.5f)).x==0&&run(TEXTURE_ONLY,38,float2(1,.5f)).x==0,"relative highlight and shadow protect");
    check(close(run(SCENE_DIM_RAMP,38,float2(.5f,.5f)).x,1),"dim scene midtone has full tonal authority");
    auto flatGuide=run(FLAT,38);
    check(flatGuide.x==0&&flatGuide.z==0,"flat scene has no resolved tonal guidance");
    auto narrowGuide=run(SCENE_NARROW_RAMP,38,float2(.5f,.5f));
    check(narrowGuide.z==1&&narrowGuide.x<.06f,"low contrast variation does not gain full authority");
    run(SCENE_SPARSE_OUTLIER,39);
    check(cachedSceneReference.w==1&&cachedSceneReference.z<.35f,"sparse outlier limits scene upper anchor");
    run(SCENE_BAD_REFERENCE,39);
    check(cachedSceneReference.w==0,"invalid color observations reject scene reference");
    LuminalRayAO_SceneAware=true;
    auto protectedFinal=run(TEXTURE_ONLY,0,float2(.2f,.5f));
    check(sceneReads==1024&&sceneLookupReads==1,"enabled composite uses shared reference once");
    check(close(cachedEvidence.z,priorEvidence.z)&&close(cachedEvidence.y,priorEvidence.y)&&close(cachedDirection.x,priorDirection.x),"scene guidance preserves raw ray and obstruction");
    float sceneFactor=run(TEXTURE_ONLY,38,float2(.2f,.5f)).x;
    check(close(protectedFinal.x,.2f-(.2f-priorFinal.x)*sceneFactor,3e-5f),"scene guide proportionally modulates applied shading");
    check(protectedFinal.x>priorFinal.x&&protectedFinal.x<=.2f,"scene shadows protected without brightening source");
    auto appliedScene=run(TEXTURE_ONLY,2,float2(.2f,.5f));
    check(close(appliedScene.x,(1-priorEvidence.z)*.3f*sceneFactor,3e-5f),"applied shadow diagnostic uses scene guide");
    auto rawScene=run(TEXTURE_ONLY,3,float2(.2f,.5f));
    check(close(rawScene.x,1-priorEvidence.z)&&sceneReads==0&&sceneLookupReads==0,"raw shadow independent of scene toggle");
    check(close(run(BLACK_RAY,0).x,.65f),"relative highlight retains source with black observed ray");
    auto blackProtected=run(BLACK_RAY,16);
    check(close(blackProtected.x,.74f),"clay uses same guided applied fade");
    auto flatPreserved=run(SLOPE,0);
    check(close(flatPreserved.x,.65f),"unresolved scene contrast preserves source");
    auto invalidPreserved=run(INVALID,0);
    check(close(invalidPreserved.x,.65f),"scene guidance cannot create ray evidence");
    LuminalRayAO_OverallStrength=0;
    auto zeroScene=run(TEXTURE_ONLY,0);
    check(close(zeroScene.x,.5f)&&sceneReads==0&&depthReads==0&&sceneLookupReads==0,"zero strength skips scene work for final");
    LuminalRayAO_OverallStrength=.3f;LuminalRayAO_Enabled=false;
    auto disabledScene=run(TEXTURE_ONLY,0);
    check(close(disabledScene.x,.5f)&&sceneReads==0&&depthReads==0&&sceneLookupReads==0,"disabled final skips scene work");
    check(run(TEXTURE_ONLY,38).z==1&&sceneReads==1024,"scene diagnostic available when shading disabled");
    LuminalRayAO_Enabled=true;LuminalRayAO_SceneAware=false;
    // On/off isolation across all inherited views and varied scenes; exact admitted stream.
    // The three applied-image paths may change, all independent diagnostics must not.
    int sceneIsolationCases=0;
    const Scene sceneCorpus[]={DARK_BLOCKER,BRIGHT_BLOCKER,TEXTURE_ONLY,SLOPE,BLACK_RAY,WHITE_RAY,OPPOSED_BLOCKERS,
        ANGULAR_FIELD,SCENE_DIM_RAMP,SCENE_BRIGHT_RAMP,SCENE_NARROW_RAMP,FLAT,INVALID,EDGE_RASTER,CORNER_MISSING,CONCORDANCE_PROFILE};
    auto same4=[](float4 a,float4 b){return a.x==b.x&&a.y==b.y&&a.z==b.z&&a.w==b.w;};
    std::mt19937 sceneRng(29029);
    std::uniform_real_distribution<float> sceneU(0,1);
    for(int trial=0;trial<128;trial++){
        Scene sample=sceneCorpus[trial%(sizeof(sceneCorpus)/sizeof(sceneCorpus[0]))];
        float2 uv{.1f+.8f*sceneU(sceneRng),.1f+.8f*sceneU(sceneRng)};
        LuminalRayAO_OverallStrength=sceneU(sceneRng);
        geometryHeading=unitAngle(360*sceneU(sceneRng));
        luminalHeading=unitAngle(360*sceneU(sceneRng));
        profileFar=sceneU(sceneRng);
        for(int view=0;view<37;view++){
            LuminalRayAO_SceneAware=false;
            auto off=run(sample,view,uv);
            float4 offEvidence=cachedEvidence,offDirection=cachedDirection;
            auto offObservations=observations;
            int offDepth=depthReads,offColor=colorReads;
            LuminalRayAO_SceneAware=true;
            auto on=run(sample,view,uv);
            check(same4(cachedEvidence,offEvidence)&&same4(cachedDirection,offDirection),"toggle preserves every inherited raw payload");
            check(depthReads==offDepth&&colorReads==offColor&&observations.size()==offObservations.size(),"toggle preserves actual ray reads");
            for(size_t i=0;i<observations.size();i++){
                auto first=offObservations[i],second=observations[i];
                check(first.light==second.light&&first.weight==second.weight&&first.distance==second.distance&&first.block==second.block,"toggle preserves admitted sample stream exactly");
            }
            if(view!=0&&view!=2&&view!=16){
                check(same4(on,off)&&sceneReads==0&&sceneLookupReads==0,"scene toggle does not affect independent views");
            }else if(view==0){
                check(on.x+1e-6f>=off.x&&on.y+1e-6f>=off.y&&on.z+1e-6f>=off.z&&on.a==off.a,"scene protection cannot increase supplemental AO");
            }else if(view==2){
                check(on.x<=off.x+1e-6f,"applied scene shade cannot exceed original AO");
            }
            sceneIsolationCases++;
        }
    }
    LuminalRayAO_SceneAware=false;LuminalRayAO_OverallStrength=.3f;
    std::mt19937 rng(26512);std::uniform_real_distribution<float> u(0,1);
    for(int i=0;i<10000;i++){
        float l=u(rng),w=.001f+u(rng)*16;
        float brightness=LuminalRayLight(l*w,w);
        check(close(brightness,l),"mean independent of support");
        check(close(brightness+LuminalRayShadowFade(brightness),1),"complement invariant");
        check(LuminalRayShadowFade(min(l+.01f,1.f))<=LuminalRayShadowFade(l)+1e-6f,"monotonic ray brightness");
    }
    std::cout<<"{\"assertions\":"<<checks<<",\"randomized_cases\":10000,\"flat_rgb\":"<<flat.x
      <<",\"default_black_ray_rgb\":"<<defaultBlack.x<<",\"dark_blocker_rgb\":"<<dark.x<<",\"bright_blocker_rgb\":"<<bright.x
      <<",\"low_depth_blocker_rgb\":"<<low.x<<",\"low_depth_blocker_obstruction\":"<<lowGap<<",\"thin_blocker_rgb\":"<<thin.x
      <<",\"dark_blocker_brightness\":"<<darkBrightness<<",\"dark_blocker_obstruction\":"<<darkBlock
      <<",\"clay_flat_r\":"<<clayFlat.x<<",\"form_flat_r\":"<<formFlat.x<<",\"form_slope_r\":"<<formSlope.x<<",\"clay_dark_r\":"<<clayDark.x<<",\"clay_bright_r\":"<<clayBright.x
      <<",\"scene_awareness\":{\"isolation_cases\":"<<sceneIsolationCases<<",\"max_affine_invariance_error\":"<<maxSceneInvarianceError
      <<",\"tested_receiver_luma\":0.2,\"scene_factor\":"<<sceneFactor<<",\"baseline_output\":"<<priorFinal.x
      <<",\"guided_output\":"<<protectedFinal.x<<",\"narrow_range_guide\":"<<narrowGuide.x<<"}"
      <<",\"concordance\":{\"witness_cases\":"<<witnessCases<<",\"max_witness_error\":"<<maxWitnessError
      <<",\"flat_mean_distance_fraction\":"<<flatDistance.x<<",\"flat_spread_fraction\":"<<flatSpread.x
      <<",\"flat_weight_fraction\":"<<flatWeight.x<<",\"flat_residual\":"<<flatResidual.x
      <<",\"dark_continuation_contrast\":"<<darkContinuation.x<<",\"bright_continuation_contrast\":"<<brightContinuation.x
      <<",\"shared_affine_prediction\":"<<darkPrediction.x<<",\"dark_residual\":"<<darkResidual.x<<",\"bright_residual\":"<<brightResidual.x<<"}"
      <<",\"angular_cases\":"<<angularCases<<",\"max_depth_heading_error_deg\":"<<worstDepthAngle<<",\"max_luminance_heading_error_deg\":"<<worstLightAngle<<",\"max_legacy_heading_error_deg\":"<<worstLegacyAngle<<",\"applied_shadow_fade\":"<<shadeView.x<<",\"edge_stress\":{";
    depthHard.report("depth_hard");std::cout<<",";
    lightHard.report("luminance_hard");std::cout<<",";
    depthSoft.report("depth_soft");std::cout<<",";
    lightSoft.report("luminance_soft");std::cout<<",";
    depthRaster.report("depth_raster_linear");std::cout<<",";
    lightRaster.report("luminance_raster_linear");std::cout<<"},\"raster_drift\":{";
    depthDrift.report("depth");std::cout<<",";lightDrift.report("luminance");std::cout<<"}}\n";
}
