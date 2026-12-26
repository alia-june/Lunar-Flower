// SPDX-License-Identifier: MIT
// Host-only FX type adapters and simulated current-frame input textures.
#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>
#include <stdexcept>
static float min(float a,float b){return std::min(a,b);}
static float max(float a,float b){return std::max(a,b);}
static int min(int a,int b){return std::min(a,b);}
static int max(int a,int b){return std::max(a,b);}
static float log2(float a){return std::log2(a);}
static float tan(float a){return std::tan(a);}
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
static float2 CAMERA_OBSCURA_PixelSize(){return{.01f,.01f};}
static bool LuminalRayAO_Enabled=true;
static float LuminalRayAO_OverallStrength=.30f;
static int LuminalRayAO_View=0;
static float LuminalRayAO_Reach=24, LuminalRayAO_CueRadius=6, LuminalRayAO_RelativeBias=.00025f, LuminalRayAO_RelativeShoulder=.004f;
static float LuminalRayAO_RaySlope=.16f, LuminalRayAO_FrontBias=.000052f, LuminalRayAO_BackThickness=.0035f;
static float3 LuminalRayAO_ClayTone{.74f,.70f,.65f},LuminalRayAO_ClayShadow{.12f,.11f,.10f},LuminalRayAO_ClayBackground{.14f,.15f,.16f};
static float LuminalRayAO_ClayFov=60;
enum Scene{CLAY_SLOPE,FLAT, DARK_BLOCKER, BRIGHT_BLOCKER, SLOPE, TEXTURE_ONLY, INVALID, BLACK_FLAT, WEST_BLOCKER, LOW_DEPTH, THIN_BLOCKER, LOW_FLAT, LOW_SLOPE, BLACK_RAY, WHITE_RAY};
static Scene scene=FLAT;
static int depthReads=0,colorReads=0;
static float CAMERA_OBSCURA_LoadDepth(float2 uv){
    depthReads++;
    if(scene==INVALID)return 0;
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
static float4 cachedEvidence{0,0,0,0},cachedDirection{0,0,0,0};
enum Sampler{CAMERA_OBSCURA_FrameColorSampler,LuminalRayAO_EvidenceSampler,LuminalRayAO_DirectionSampler};
static float4 tex2Dlod(Sampler sampler,float4 coords){
    if(sampler==LuminalRayAO_EvidenceSampler)return cachedEvidence;
    if(sampler==LuminalRayAO_DirectionSampler)return cachedDirection;
    colorReads++;
    float value=.65f;
    if(scene==BLACK_FLAT)value=0;
    if((scene==DARK_BLOCKER||scene==LOW_DEPTH)&&coords.x>.53f)value=.04f;
    if(scene==THIN_BLOCKER&&abs(coords.x-.56f)<.0002f)value=.04f;
    if(scene==WEST_BLOCKER&&coords.x<.47f)value=.04f;
    if(scene==BRIGHT_BLOCKER&&coords.x>.53f)value=.95f;
    if(scene==BLACK_RAY&&coords.x>.5f)value=0;
    if(scene==WHITE_RAY&&coords.x>.5f)value=1;
    if(scene==TEXTURE_ONLY)value=clamp(coords.x,0,1);
    return {value,value,value,.7f};
}
#include "LUNAR_FLOWER_LuminalRayMath.fxh"
#include "extracted.hpp"
static int checks=0;
static void check(bool pass,const char* label){checks++;if(!pass)throw std::runtime_error(label);}
static bool close(float a,float b,float tolerance=1e-5f){return abs(a-b)<=tolerance;}
static float4 run(Scene s,int view=0){
    scene=s;LuminalRayAO_View=view;depthReads=0;colorReads=0;
    float2 uv{.5f,.5f}; float4 position{0,0,0,1};
    LuminalRayAO_TracePS(position,uv,cachedEvidence,cachedDirection);
    check(depthReads<=23,"one march plus six local probes and receiver");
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
      <<",\"applied_shadow_fade\":"<<shadeView.x<<"}\n";
}
