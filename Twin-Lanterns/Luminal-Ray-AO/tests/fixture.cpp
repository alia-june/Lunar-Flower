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
static bool LuminalRayAO_ConcordanceEnabled=false;
static float LuminalRayAO_ConcordanceShare=.75f;
// Unit gain for inherited exact preservation; explicit gain-4 tests follow.
static float LuminalRayAO_ConcordanceApplicationGain=1.f;
// Disable optional neighbor sampling for inherited regressions.
static float LuminalRayAO_FeatherStrength=0.f, LuminalRayAO_FeatherRadius=2.f, LuminalRayAO_FeatherDepthTolerance=.004f;
static bool featherFixture=false;
static float2 featherCenter{.5f,.5f};
static float neighborDepth=.2f;
static float4 neighborEvidence{0,0,.6f,1},neighborDirection{1,0,1,.6f};
static int featherFieldReads=0;
static bool isFeatherNeighbor(float2 uv){
    return featherFixture && length(uv-featherCenter)>0.00001f;
}
static int LuminalRayAO_View=0;
static float LuminalRayAO_Reach=24, LuminalRayAO_CueRadius=6, LuminalRayAO_RelativeBias=.00025f, LuminalRayAO_RelativeShoulder=.004f;
static float LuminalRayAO_RaySlope=.16f, LuminalRayAO_FrontBias=.000052f, LuminalRayAO_BackThickness=.0035f;
static float3 LuminalRayAO_ClayTone{.74f,.70f,.65f},LuminalRayAO_ClayShadow{.12f,.11f,.10f},LuminalRayAO_ClayBackground{.14f,.15f,.16f};
static float LuminalRayAO_ClayFov=60;
enum Scene{CLAY_SLOPE,FLAT, DARK_BLOCKER, BRIGHT_BLOCKER, SLOPE, TEXTURE_ONLY, INVALID, BLACK_FLAT, WEST_BLOCKER, LOW_DEPTH, THIN_BLOCKER, LOW_FLAT, LOW_SLOPE, BLACK_RAY, WHITE_RAY, ANGULAR_FIELD, ANGULAR_MISSING, OPPOSED_BLOCKERS, EDGE_FIELD, EDGE_RASTER, CORNER_MISSING, NARROW_SLIT, CONCORDANCE_PROFILE, SCENE_DIM_RAMP, SCENE_BRIGHT_RAMP, SCENE_NARROW_RAMP, SCENE_SPARSE_OUTLIER, SCENE_BAD_REFERENCE,TRANSITION_RAMP,TRANSITION_CONFLICT};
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
    if(isFeatherNeighbor(uv))return neighborDepth;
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
    if(sampler==LuminalRayAO_EvidenceSampler){if(isFeatherNeighbor(coords.xy())){featherFieldReads++;return neighborEvidence;}return cachedEvidence;}
    if(sampler==LuminalRayAO_DirectionSampler){if(isFeatherNeighbor(coords.xy())){featherFieldReads++;return neighborDirection;}return cachedDirection;}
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
    if(scene==TRANSITION_RAMP||scene==TRANSITION_CONFLICT){
        float px=pixelOffset(coords.xy()).x;
        value=clamp(.45f+.022f*px,0.f,1.f);
        if(scene==TRANSITION_CONFLICT&&px>6.001f)value=clamp(.582f-.065f*(px-6.f),0.f,1.f);
    }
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
    float2 receiverUv=uv;
    if((view==50||view==59)&&uv.y>=.25f&&uv.y<.75f)
        receiverUv={(uv.x-(uv.x>=.5f?.5f:0.f))*2,(uv.y-.25f)*2};
    LuminalRayAO_TracePS(position,receiverUv,cachedEvidence,cachedDirection);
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
    // One-ray concordance: sampled flat ramp with no obstruction and full depth interval.
    fixturePixel={.01f,.01f};LuminalRayAO_Reach=24;LuminalRayAO_CueRadius=6;
    LuminalRayAO_RaySlope=0;LuminalRayAO_OverallStrength=.3f;LuminalRayAO_Enabled=true;
    LuminalRayAO_SceneAware=false;LuminalRayAO_ConcordanceShare=1;LuminalRayAO_ConcordanceEnabled=false;
    auto concordanceOff=run(TRANSITION_RAMP,0);float originalLight=cachedEvidence.z;
    auto originalStream=observations;int originalDepthReads=depthReads,originalColorReads=colorReads;
    LuminalRayAO_ConcordanceEnabled=true;auto concordanceOn=run(TRANSITION_RAMP,0);
    float candidateLight=cachedDirection.w;
    check(cachedEvidence.y==0&&cachedEvidence.z==originalLight&&depthReads==originalDepthReads&&colorReads==originalColorReads&&observations.size()==originalStream.size(),"one-ray concordance preserves primary and sample counts");
    for(size_t j=0;j<originalStream.size();j++){
        auto a=originalStream[j],b=observations[j];
        check(a.light==b.light&&a.weight==b.weight&&a.distance==b.distance&&a.block==b.block,"one-ray concordance preserves admitted stream");
    }
    check(concordanceOn.x<concordanceOff.x&&candidateLight<originalLight,"coherent transition reclaims near detail through one fade");
    auto nearView=run(TRANSITION_RAMP,40);float nearL=cachedEvidence.x;
    auto farView=run(TRANSITION_RAMP,41);float farL=cachedEvidence.x;
    run(TRANSITION_RAMP,42);float nearWeightShare=cachedEvidence.x;
    run(TRANSITION_RAMP,43);float observedDelta=cachedEvidence.x;
    run(TRANSITION_RAMP,44);float predictedDelta=cachedEvidence.x;
    run(TRANSITION_RAMP,45);float agreement=cachedEvidence.x;
    run(TRANSITION_RAMP,51);float blend=cachedEvidence.x;
    check(nearView.z==1&&farView.z==1&&nearL<farL&&close(nearWeightShare*nearL+(1-nearWeightShare)*farL,originalLight),"complementary distance profiles reconstruct primary brightness");
    check(close(observedDelta,farL-nearL)&&close(observedDelta,predictedDelta)&&close(agreement,1),"affine observed transition agrees with existing cross prediction");
    run(TRANSITION_RAMP,52);float fittedEndpoint=cachedEvidence.x;
    check(close(blend,1)&&close(candidateLight,fittedEndpoint),"admitted endpoint uses full configured share without duplicate attenuation");
    float oldCandidate=originalLight+agreement*4*nearWeightShare*(1-nearWeightShare)*(nearL-originalLight);
    float oldOutput=.45f*(1-.3f*(1-oldCandidate));
    check(abs(concordanceOn.x-concordanceOff.x)>abs(oldOutput-concordanceOff.x)*1.5f,"endpoint reconstruction improves broad-ramp correction over v0.3.0 mixture");
    run(TRANSITION_RAMP,54);check(close(cachedEvidence.x,fittedEndpoint-originalLight),"headroom diagnostic measures unattenuated endpoint difference");
    auto concordanceStatus=run(TRANSITION_RAMP,49);check(cachedEvidence.x==6&&concordanceStatus.y==1,"concordant transition status");
    LuminalRayAO_ConcordanceEnabled=false;auto conflictOff=run(TRANSITION_CONFLICT,0);
    LuminalRayAO_ConcordanceEnabled=true;auto conflictOn=run(TRANSITION_CONFLICT,0);
    run(TRANSITION_CONFLICT,49);check(cachedEvidence.x==5&&conflictOn.x==conflictOff.x,"opposed local and observed transitions abstain");
    LuminalRayAO_ConcordanceShare=0;
    check(run(TRANSITION_RAMP,0).x==concordanceOff.x&&cachedDirection.w==1,"zero concordance authority restores original");
    LuminalRayAO_ConcordanceShare=1;
    // Same-frame comparison exercises exact final-image law with toggle forced only for diagnostics.
    for(bool protect:{false,true}){
        LuminalRayAO_SceneAware=protect;LuminalRayAO_ConcordanceEnabled=false;
        auto expectedLeft=run(TRANSITION_RAMP,0);
        LuminalRayAO_ConcordanceEnabled=true;auto expectedRight=run(TRANSITION_RAMP,0);
        LuminalRayAO_ConcordanceEnabled=false;
        auto leftPair=run(TRANSITION_RAMP,50,{.25f,.5f});
        auto rightPair=run(TRANSITION_RAMP,50,{.75f,.5f});
        check(close(leftPair.x,expectedLeft.x)&&close(rightPair.x,expectedRight.x),"one-ray same-frame copies match real composites");
        auto deltaDisplay=run(TRANSITION_RAMP,48);float deltaL=expectedRight.x-expectedLeft.x;
        check(close(deltaDisplay.x,clamp(deltaL*32,0,1))&&close(deltaDisplay.y,clamp(-deltaL*32,0,1)),"one-ray difference equals applied rendered luminance");
        check(run(TRANSITION_RAMP,50,{.25f,.1f}).x==0,"comparison letterbox");
    }
    LuminalRayAO_SceneAware=false;LuminalRayAO_ConcordanceEnabled=false;
    // Independent direct law: both orientations, all abstentions, normalized bounds.
    float4 nearRecord{.2f,3.f,1.f,1.f},farRecord{.8f,9.f,1.f,1.f};
    float4 endpointRecord{.1f,.05f,.9f,1.f};
    auto mix=LuminalRayAO_Concordance(.5f,nearRecord,farRecord,endpointRecord,.1f,1,1);
    check(close(mix.x,.1f)&&close(mix.y,1)&&close(mix.z,1)&&mix.w==6,"coherent equal-weight brightening trend reaches supported near endpoint");
    check(LuminalRayAO_Concordance(.5f,nearRecord,farRecord,endpointRecord,.1f,1,0).x==.5f,"zero share preserves primary in direct law");
    // Independently vary brightness, mass, sign, and maximum share for the convex bound.
    std::mt19937 lawRng(27030);std::uniform_real_distribution<float> lawU(0,1);
    for(int trial=0;trial<10000;trial++){
        float a=lawU(lawRng),b=lawU(lawRng),n=.001f+lawU(lawRng),f=.001f+lawU(lawRng),share=lawU(lawRng);
        float primary=(n*a+f*b)/(n+f),dy=b-a;
        float prediction=(trial%2==0?1.f:-1.f)*dy*(.1f+2.f*lawU(lawRng));
        auto result=LuminalRayAO_Concordance(primary,{a,3,n,1},{b,9,f,1},{a,min(a,b),max(a,b),1},prediction/6,1,share);
        check(result.x>=min(a,primary)-1e-6f&&result.x<=max(a,primary)+1e-6f&&result.z>=0&&result.z<=share+1e-6f,"one-ray convex bound and authority");
        if(dy*prediction<0)check(result.x==primary&&result.z==0,"discordant sign preserves primary");
    }
    auto reverse=LuminalRayAO_Concordance(.5f,farRecord,nearRecord,endpointRecord,-.1f,1,1);
    check(reverse.x==.5f&&reverse.w==3,"invalid swapped distance order abstains");
    nearRecord.x=.8f;farRecord.x=.2f;endpointRecord.x=.9f;
    auto darkTrend=LuminalRayAO_Concordance(.5f,nearRecord,farRecord,endpointRecord,-.1f,1,1);
    check(close(darkTrend.x,.9f)&&darkTrend.w==6,"coherent darkening trend can lighten output");
    check(LuminalRayAO_Concordance(.5f,nearRecord,farRecord,endpointRecord,.1f,1,1).w==5,"opposite signs reject");
    check(LuminalRayAO_Concordance(.5f,nearRecord,farRecord,endpointRecord,-.1f,0,1).w==3,"missing cross rejects");
    check(LuminalRayAO_Concordance(.5f,nearRecord,{.2f,9,0,0},endpointRecord,-.1f,1,1).w==1,"near-only primary remains primary");
    check(LuminalRayAO_Concordance(.5f,{.8f,3,0,0},farRecord,endpointRecord,-.1f,1,1).w==2,"far-only primary remains primary");
    check(LuminalRayAO_Concordance(-1,nearRecord,farRecord,endpointRecord,-.1f,1,1).x==-1,"absent primary sentinel remains absent");
    check(LuminalRayAO_Concordance(.5f,nearRecord,farRecord,endpointRecord,0,1,1).w==4,"neutral projected cue abstains");
    check(LuminalRayAO_Concordance(.5f,nearRecord,farRecord,endpointRecord,-.01f,1,1).w==7,"weak trend magnitude rejects endpoint");
    auto weakMass=nearRecord;weakMass.z=.01f;
    check(LuminalRayAO_Concordance(.5f,weakMass,farRecord,endpointRecord,-.1f,1,1).w==7,"insufficient profile mass rejects endpoint");
    check(LuminalRayAO_Concordance(.5f,nearRecord,farRecord,{1.f,.1f,.9f,1},-.1f,1,1).w==8,"out of range endpoint rejects");
    check(LuminalRayAO_Concordance(.5f,nearRecord,farRecord,{.3f,.1f,.9f,1},-.1f,1,1).w==8,"contradictory endpoint rejects");
    check(LuminalRayAO_Concordance(.5f,nearRecord,farRecord,{.9f,.1f,.9f,0},-.1f,1,1).w==8,"unsupported fit rejects");
    check(close(LuminalRayAO_Concordance(.5f,nearRecord,farRecord,endpointRecord,-.05f,1,.4f).x,.66f),"agreement is admission not additional attenuation");
    geometryHeading={1,0};luminalHeading={1,0};run(ANGULAR_FIELD,46);
    check(cachedEvidence.w==1&&close(cachedEvidence.x,1),"parallel depth and light heading diagnostic");
    luminalHeading={-1,0};run(ANGULAR_FIELD,46);
    check(cachedEvidence.w==1&&close(cachedEvidence.x,-1),"opposed depth and light heading diagnostic");
    // Reconstruct the two summaries independently from the exact admitted stream.
    std::mt19937 transitionRng(20261226);std::uniform_real_distribution<float> transitionU(0,1);
    int partitionCases=0,matchedCases=0,endpointCases=0,boundedCases=0;double transitionMaxError=0,endpointMaxError=0;
    for(int trial=0;trial<300;trial++){
        LuminalRayAO_Reach=8+24*transitionU(transitionRng);LuminalRayAO_CueRadius=2+10*transitionU(transitionRng);
        LuminalRayAO_RaySlope=trial%3==0?0:.16f*transitionU(transitionRng);
        Scene sample=trial%3==0?TRANSITION_RAMP:trial%3==1?TEXTURE_ONLY:CONCORDANCE_PROFILE;
        run(sample,40);
        double nw=0,fw=0,nl=0,fl=0,firstD=1000,lastD=0;
        for(auto o:observations){firstD=std::min(firstD,(double)o.distance);lastD=std::max(lastD,(double)o.distance);}
        for(auto o:observations){
            double coordinate=lastD-firstD<=.0001?0:(o.distance-firstD)/(lastD-firstD);
            double nearMass=o.weight*(1-coordinate),farMass=o.weight*coordinate;
            nw+=nearMass;fw+=farMass;nl+=nearMass*o.light;fl+=farMass*o.light;
        }
        check((cachedEvidence.w>.5f)==(nw>1e-6),"near partition validity matches admitted stream");
        if(nw>1e-6){double error=std::abs(cachedEvidence.x-nl/nw);transitionMaxError=std::max(transitionMaxError,error);check(error<2e-5,"near partition mean matches independent reducer");}
        run(sample,41);
        check((cachedEvidence.w>.5f)==(fw>1e-6),"far partition validity matches admitted stream");
        if(fw>1e-6){double error=std::abs(cachedEvidence.x-fl/fw);transitionMaxError=std::max(transitionMaxError,error);check(error<2e-5,"far partition mean matches independent reducer");}
        if(nw>1e-6&&fw>1e-6){
            run(sample,43);check(close(cachedEvidence.x,float(fl/fw-nl/nw),2e-5f),"observed transition matches independent reduction");matchedCases++;
        }
        // Independent two-pass double fit from the admission witness, not the shader recurrence.
        double totalW=0,weightedX=0,weightedY=0,lo=1,hi=0;
        for(auto o:observations){totalW+=o.weight;weightedX+=o.weight*(double)o.distance;weightedY+=o.weight*(double)o.light;lo=std::min(lo,(double)o.light);hi=std::max(hi,(double)o.light);}
        double meanX=totalW>0?weightedX/totalW:0,meanY=totalW>0?weightedY/totalW:0,variance=0,covariance=0;
        if(totalW>1e-6)for(auto o:observations){variance+=o.weight*(o.distance-meanX)*(o.distance-meanX)/totalW;covariance+=o.weight*(o.distance-meanX)*(o.light-meanY)/totalW;}
        run(sample,52);
        bool fitAvailable=totalW>1e-6&&lastD-firstD>.0001&&variance>1e-8;
        check((cachedEvidence.w>.5f)==fitAvailable,"endpoint fit validity matches admitted distance support");
        if(fitAvailable){
            double fitted=meanY+(covariance/variance)*(firstD-meanX);
            double bounded=std::max(lo,std::min(hi,fitted));
            if(fitted<lo-1e-7||fitted>hi+1e-7)boundedCases++;
            double err=std::abs(cachedEvidence.x-bounded);
            endpointMaxError=std::max(endpointMaxError,err);
            check(err<2e-5,"bounded endpoint matches independent weighted regression");
            check(cachedEvidence.x>=lo-1e-6&&cachedEvidence.x<=hi+1e-6,"endpoint stays inside actual sample range");
            endpointCases++;
            run(sample,53);check(close(cachedEvidence.x,float(hi-lo),2e-5f),"observed brightness range matches admitted samples");
        }
        partitionCases++;
    }
    LuminalRayAO_Reach=24;LuminalRayAO_CueRadius=6;LuminalRayAO_RaySlope=.16f;
    float defaultScaleChanges[3]={0,0,0};int scaleIndex=0;
    for(float2 scale:{float2(1.f/1920,1.f/1080),float2(1.f/2560,1.f/1440),float2(1.f/3840,1.f/2160)}){
        fixturePixel=scale;LuminalRayAO_ConcordanceEnabled=false;auto off=run(TRANSITION_RAMP,0);
        LuminalRayAO_ConcordanceEnabled=true;auto on=run(TRANSITION_RAMP,0);
        run(TRANSITION_RAMP,49);
        check(cachedEvidence.x==6&&abs(on.x-off.x)>1e-5f,"adaptive profile admits default-slope short ray without extra sampling");
        float oldScaleChanges[3]={-.00134206f,-.00140136f,-.00150058f};
        check(abs(on.x-off.x)>abs(oldScaleChanges[scaleIndex])*1.5f,"endpoint increases actual default-scale correction over prior candidate");
        defaultScaleChanges[scaleIndex++]=on.x-off.x;
    }
    // Independent application stage. A gain-one selection must equal the previous candidate.
    float gainScaleDeltas[3]={0,0,0},gainScaleRatios[3]={0,0,0};int gainScaleIndex=0;
    LuminalRayAO_Reach=24;LuminalRayAO_CueRadius=6;LuminalRayAO_RaySlope=.16f;LuminalRayAO_OverallStrength=.3f;
    for(float2 scale:{float2(1.f/1920,1.f/1080),float2(1.f/2560,1.f/1440),float2(1.f/3840,1.f/2160)}){
        fixturePixel=scale;LuminalRayAO_ConcordanceEnabled=false;auto baseImage=run(TRANSITION_RAMP,0);
        LuminalRayAO_ConcordanceEnabled=true;LuminalRayAO_ConcordanceApplicationGain=1;auto unitImage=run(TRANSITION_RAMP,0);
        float rawBrightness=cachedEvidence.z,admittedBrightness=cachedDirection.w;
        int oldDepth=depthReads,oldColor=colorReads;auto oldStream=observations;
        LuminalRayAO_ConcordanceApplicationGain=4;auto boostedImage=run(TRANSITION_RAMP,0);
        check(cachedEvidence.z==rawBrightness&&cachedDirection.w==admittedBrightness&&depthReads==oldDepth&&colorReads==oldColor&&observations.size()==oldStream.size(),"application gain never changes evidence or sample counts");
        for(size_t j=0;j<oldStream.size();j++){
            auto a=oldStream[j],b=observations[j];check(a.light==b.light&&a.weight==b.weight&&a.distance==b.distance&&a.block==b.block,"application gain preserves primary admission stream");
        }
        float delta=boostedImage.x-baseImage.x,previousDelta=unitImage.x-baseImage.x;
        check(close(delta,previousDelta*4,2e-5f)&&abs(delta)>abs(previousDelta),"gain four magnifies actual nonclipped correction fourfold");
        gainScaleDeltas[gainScaleIndex]=delta;gainScaleRatios[gainScaleIndex++]=abs(delta/previousDelta);
        auto actualDelta=run(TRANSITION_RAMP,48);
        check(close(actualDelta.x,clamp(delta*32,0,1))&&close(actualDelta.y,clamp(-delta*32,0,1)),"boosted image delta matches actual candidate composite");
        auto appliedDelta=run(TRANSITION_RAMP,55);float fd=delta/.45f;
        check(close(appliedDelta.x,clamp(fd*32,0,1))&&close(appliedDelta.y,clamp(-fd*32,0,1)),"applied fade view isolates receiver luminance");
        auto clipping=run(TRANSITION_RAMP,56);
        check(close(clipping.x,0)&&close(clipping.y,1)&&clipping.z==1,"unclipped requested correction is fully retained");
        LuminalRayAO_ConcordanceApplicationGain=0;
        check(run(TRANSITION_RAMP,0).x==baseImage.x&&cachedDirection.w==1,"gain zero bypasses optional correction");
    }
    // Verify whole composite shares the gain and the scene-aware master protection.
    fixturePixel={.01f,.01f};LuminalRayAO_RaySlope=0;LuminalRayAO_ConcordanceApplicationGain=4;
    for(bool protect:{false,true}){
        LuminalRayAO_SceneAware=protect;LuminalRayAO_ConcordanceEnabled=false;auto left=run(TRANSITION_RAMP,0);
        LuminalRayAO_ConcordanceEnabled=true;auto right=run(TRANSITION_RAMP,0);
        auto boostedPairLeft=run(TRANSITION_RAMP,50,{.25f,.5f});auto boostedPairRight=run(TRANSITION_RAMP,50,{.75f,.5f});
        check(close(boostedPairLeft.x,left.x)&&close(boostedPairRight.x,right.x),"boosted same-frame A/B matches ordinary composites");
        auto fade=run(TRANSITION_RAMP,2);
        check(fade.x>=0&&fade.x<=.3f+1e-6f,"gain never exceeds overall strength");
    }
    LuminalRayAO_SceneAware=false;LuminalRayAO_ConcordanceApplicationGain=8;
    auto clipped=run(TRANSITION_RAMP,56);check(clipped.x>0&&clipped.y<1&&clipped.z==1,"clipping view reports bounded correction");
    auto clippedFade=run(TRANSITION_RAMP,2);check(close(clippedFade.x,.3f),"application darkening stops at master strength");
    LuminalRayAO_OverallStrength=0;check(close(run(TRANSITION_RAMP,0).x,.45f),"zero master retains source at maximum application gain");
    LuminalRayAO_OverallStrength=.3f;LuminalRayAO_ConcordanceEnabled=false;
    // Direct signed transfer tests include highlight recovery, clipping, zero/no-evidence identity and bounds.
    check(close(LuminalRayAO_ApplicationShadow(.4f,.45f,4),.6f),"gain acts only on signed correction");
    check(close(LuminalRayAO_ApplicationShadow(.4f,.35f,4),.2f),"brightening uses the same signed gain");
    check(LuminalRayAO_ApplicationShadow(.4f,.2f,8)==0&&LuminalRayAO_ApplicationShadow(.4f,.8f,8)==1,"gain clips at both complementary endpoints");
    check(LuminalRayAO_ApplicationShadow(.4f,.4f,8)==.4f,"zero admitted correction cannot be amplified");
    check(LuminalRayAO_ApplicationShadow(.4f,.45f,-1)==.4f&&close(LuminalRayAO_ApplicationShadow(.4f,.45f,100),.8f),"application gain parameter is bounded");
    for(int trial=0;trial<10000;trial++){
        float a=lawU(lawRng),b=lawU(lawRng),g=lawU(lawRng)*8;
        float selected=LuminalRayAO_ApplicationShadow(a,b,g);
        check(selected>=0&&selected<=1&&close(selected,clamp(a+g*(b-a),0,1)),"bounded signed fade application oracle");
        check(LuminalRayAO_ApplicationShadow(a,b,0)==a&&LuminalRayAO_ApplicationShadow(a,b,1)==b,"zero and legacy gain exact identities");
    }
    // Exercise the actual extracted composite against deliberately heterogeneous captured fields.
    LuminalRayAO_ConcordanceEnabled=true;
    LuminalRayAO_ConcordanceApplicationGain=4;
    fixturePixel={.01f,.01f};scene=FLAT;
    featherFixture=true;
    const float4 centerEvidence{0,0,.6f,1},centerDirection{1,0,1,.4f};
    cachedEvidence=centerEvidence;cachedDirection=centerDirection;
    const float raw=.4f,candidate=.6f;
    auto feather=[&](float a,float b){return LuminalRayAO_FeatherShadow(featherCenter,a,b,centerEvidence,centerDirection,.2f);};
    depthReads=0;featherFieldReads=0;
    check(feather(raw,candidate).x==candidate&&depthReads==0&&featherFieldReads==0,"disabled feather exactly bypasses reads");
    LuminalRayAO_FeatherStrength=1;
    depthReads=0;featherFieldReads=0;
    auto taper=feather(raw,candidate);
    check(close(taper.x,.44f)&&close(taper.y,1),"same-surface neutral neighbors taper admitted correction");
    check(depthReads==4&&featherFieldReads==8,"feather has four depth and eight field reads");
    depthReads=0;featherFieldReads=0;
    check(feather(raw,raw).x==raw&&depthReads==0&&featherFieldReads==0,"zero receiver admission stays zero without reads");
    neighborDirection.w=.4f;
    check(close(feather(raw,candidate).x,candidate),"uniform correction is preserved");
    neighborDirection.w=.8f;
    check(close(feather(raw,candidate).x,.44f),"opposite correction cannot reverse receiver sign");
    neighborDepth=.19f;
    check(feather(raw,candidate).x==candidate&&feather(raw,candidate).y==0,"depth discontinuity prevents feather bleed");
    neighborDepth=0;
    check(feather(raw,candidate).x==candidate,"invalid neighbor depth is rejected");
    neighborDepth=.2f;neighborEvidence.z=.9f;
    check(feather(raw,candidate).x==candidate,"primary luminance discontinuity prevents feather bleed");
    neighborEvidence.z=.6f;neighborDirection={-1,0,1,.6f};
    check(feather(raw,candidate).x==candidate,"opposed heading prevents feather bleed");
    neighborDirection={1,0,1,.6f};
    LuminalRayAO_FeatherStrength=.75f;
    check(close(feather(raw,candidate).x,.48f),"default feather is a proportional blend");
    // Verify the final path and diagnostics consume the same signed, feathered fade.
    float4 pos{0,0,0,1};
    LuminalRayAO_View=0;
    auto featherImage=LuminalRayAO_DisplayPS(pos,featherCenter);
    check(close(featherImage.x,.65f*(1-.3f*.72f)),"final image uses feathered correction before gain");
    LuminalRayAO_View=57;
    auto featherDelta=LuminalRayAO_DisplayPS(pos,featherCenter);
    LuminalRayAO_FeatherStrength=0;LuminalRayAO_View=0;
    auto unfeatherImage=LuminalRayAO_DisplayPS(pos,featherCenter);
    check(close(featherDelta.x,saturate((featherImage.x-unfeatherImage.x)*32))&&featherDelta.y==0,"feather delta represents actual rendered difference");
    LuminalRayAO_FeatherStrength=.75f;LuminalRayAO_View=59;
    check(close(LuminalRayAO_DisplayPS(pos,{.25f,.5f}).x,unfeatherImage.x)&&close(LuminalRayAO_DisplayPS(pos,{.75f,.5f}).x,featherImage.x),"feather split matches both actual outputs");
    LuminalRayAO_View=58;
    check(close(LuminalRayAO_DisplayPS(pos,featherCenter).x,1),"feather support view reports compatible neighbors");
    // Check monotone cubic depth attenuation and both signs of the correction against an independent scalar oracle.
    float worstFeatherError=0;
    for(int trial=0;trial<2000;trial++){
        float receiverLight=.2f+.6f*lawU(lawRng);
        float targetLight=lawU(lawRng);
        float adjoiningLight=lawU(lawRng);
        float depthGap=.008f*lawU(lawRng);
        float turn=lawU(lawRng)*180;
        LuminalRayAO_FeatherStrength=lawU(lawRng);
        neighborDepth=.2f*(1-depthGap);
        neighborEvidence={0,0,receiverLight,1};
        neighborDirection=float4(unitAngle(turn),1,adjoiningLight);
        float center=(1-receiverLight),chosen=(1-targetLight);
        float correction=chosen-center,neighborCorrection=receiverLight-adjoiningLight;
        double t=std::min<double>(1.0,double(depthGap)/.004);
        double weight=(1-3*t*t+2*t*t*t)*std::max<double>(0.0,std::cos(double(turn)*3.141592653589793/180));
        if(correction*neighborCorrection<0)neighborCorrection=0;
        float expected=clamp(center+correction+LuminalRayAO_FeatherStrength*
            float((correction+4*weight*neighborCorrection)/(1+4*weight)-correction),0,1);
        auto actual=LuminalRayAO_FeatherShadow(featherCenter,center,chosen,float4(0,0,receiverLight,1),float4(1,0,1,targetLight),.2f);
        worstFeatherError=max(worstFeatherError,abs(actual.x-expected));
        check(close(actual.x,expected,2e-5f),"feather signed weighted transfer matches independent oracle");
        check(actual.x>=0&&actual.x<=1&&(actual.x-center)*correction>=-1e-7f,"feather fade stays bounded and sign coherent");
    }
    featherFixture=false;LuminalRayAO_FeatherStrength=0;
    LuminalRayAO_ConcordanceEnabled=false;
    LuminalRayAO_ConcordanceApplicationGain=1;LuminalRayAO_RaySlope=.16f;
    std::cout<<"{\"assertions\":"<<checks<<",\"feather_oracle_cases\":2000,\"feather_max_oracle_error\":"<<worstFeatherError<<",\"one_ray_concordance\":{\"primary_rgb\":"<<concordanceOff.x<<",\"candidate_rgb\":"<<concordanceOn.x<<",\"primary_light\":"<<originalLight<<",\"candidate_light\":"<<candidateLight<<",\"endpoint\":"<<fittedEndpoint<<",\"previous_candidate_rgb\":"<<oldOutput<<",\"endpoint_cases\":"<<endpointCases<<",\"bounded_fit_cases\":"<<boundedCases<<",\"endpoint_max_error\":"<<endpointMaxError<<",\"near_light\":"<<nearL<<",\"far_light\":"<<farL<<",\"trend_agreement\":"<<agreement<<",\"blend_weight\":"<<blend<<",\"partition_cases\":"<<partitionCases<<",\"both_present_cases\":"<<matchedCases<<",\"partition_max_error\":"<<transitionMaxError<<",\"default_slope_scale_deltas\":["<<defaultScaleChanges[0]<<","<<defaultScaleChanges[1]<<","<<defaultScaleChanges[2]<<"],\"gain_four_scale_deltas\":["<<gainScaleDeltas[0]<<","<<gainScaleDeltas[1]<<","<<gainScaleDeltas[2]<<"],\"gain_four_scale_ratios\":["<<gainScaleRatios[0]<<","<<gainScaleRatios[1]<<","<<gainScaleRatios[2]<<"]},\"randomized_cases\":10000,\"flat_rgb\":"<<flat.x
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
