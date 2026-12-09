"""Same-invocation capture tests. CPU fixtures are not GPU/frame-generation tests."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
TWIN = (ROOT / 'Twin-Lanterns').exists()
EFFECTS = sorted((ROOT/'Twin-Lanterns').glob('*/reshade-shaders/**/effects/*.fx')) if TWIN else sorted((ROOT/'effects').glob('*.fx'))

def block(text, token):
    start=text.index(token); pos=text.index('{', start); end=pos+1; depth=1
    while depth:
        depth+=(text[end]=='{')-(text[end]=='}'); end+=1
    return text[start:end]

SHIM=r'''
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <iostream>
struct float2 {float x,y;float2(float a,float b):x(a),y(b){}};
struct float4 {
    union {struct{float x,y,z,w;};struct{float r,g,b,a;};};
    float4(float X=0,float Y=0,float Z=0,float W=0):x(X),y(Y),z(Z),w(W){}
    float4(float2 v,float z,float w):float4(v.x,v.y,z,w){}
    float2 rg()const{return {x,y};}
};
constexpr int FrameInputLiveColor=0,FrameInputLiveDepth=1;
constexpr int CAMERA_OBSCURA_FrameDepthSampler=2,OSCO_RM_DepthSampler=3;
bool FrameInputHasDepth=true;
float4 liveColor[4],liveDepth[4],ownedColor[4],ownedDepth[4];
float clamp01(float v){return std::max(0.f,std::min(1.f,v));}
int point(float t){return std::min(1,int(clamp01(t)*2));}
float4 tex2Dlod(int sampler,float4 uv){
    float4* data=sampler==0?liveColor:sampler==1?liveDepth:ownedDepth;
    if(sampler!=2)return data[point(uv.x)+2*point(uv.y)];
    float x=clamp01(uv.x)*2-.5f,y=clamp01(uv.y)*2-.5f;
    int ix=int(std::floor(x)),iy=int(std::floor(y));
    float fx=x-ix,fy=y-iy;float4 v;
    for(int j=0;j<2;j++)for(int i=0;i<2;i++){
        float w=(i?fx:1-fx)*(j?fy:1-fy);
        auto p=data[std::clamp(ix+i,0,1)+2*std::clamp(iy+j,0,1)];
        v.x+=p.x*w;v.y+=p.y*w;
    }
    return v;
}
float2 OSCO_RM_ClampUV(float2 uv){return {clamp01(uv.x),clamp01(uv.y)};}
void check(bool ok){if(!ok)throw std::runtime_error("frame input assertion");}
void near(float a,float b){check(std::abs(a-b)<1.e-6f);}
'''
CASES=r'''
void snapshot(){
 for(int k=0;k<4;k++){
  float4 c;float2 d(0,0);capture({(k%2)*.5f+.25f,(k/2)*.5f+.25f},c,d);
  ownedColor[k]=c;ownedDepth[k]=float4(d.x,d.y,0,0);
 }
}
int main(){try{
 for(int k=0;k<4;k++){liveColor[k]=float4(-.2f,2.f,10000.f,k);liveDepth[k]=float4(.2f+.1f*k);}
 snapshot();
 for(int k=0;k<4;k++){near(ownedColor[k].r,-.2f);near(ownedColor[k].g,2.f);near(ownedColor[k].b,10000.f);near(ownedDepth[k].y,1.f);}
 // Snapshot depth after conversion must match the old raw-before-linearize policy.
 for(int k=0;k<20;k++){
  float2 uv(.1f+.04f*k,.3f+.01f*k);float a=readDepth(uv);float b=reference(uv);near(a,b);
 }
 float before=readDepth({.25f,.25f});
 for(int k=0;k<4;k++){liveColor[k]=float4(.9f);liveDepth[k]=float4(.7f);}
 near(readDepth({.25f,.25f}),before);near(ownedColor[0].r,-.2f);
 snapshot();near(ownedColor[0].r,.9f);near(ownedDepth[0].x,.7f);
 // Missing depth clears both evidence and old raw data on the next invocation.
 FrameInputHasDepth=false;snapshot();
 for(auto d:ownedDepth){near(d.x,-1.f);near(d.y,0.f);}near(readDepth({.5f,.5f}),INVALID_RESULT);
 FrameInputHasDepth=true;
 for(float bad:{-1.f,1.1f,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity(),-std::numeric_limits<float>::infinity()}){
  for(auto&d:liveDepth)d=float4(bad);snapshot();
  for(auto d:ownedDepth){near(d.x,-1.f);near(d.y,0.f);}near(readDepth({.5f,.5f}),INVALID_RESULT);
 }
 // Raw endpoints are valid inputs; the host's existing sky/near policy still decides admission.
 for(float good:{0.f,.000001f,.3f,.999999f,1.f}){
  for(auto&d:liveDepth)d=float4(good);snapshot();
  for(auto d:ownedDepth){near(d.x,good);near(d.y,1.f);}
 }
 // No interpolation through an invalid texel may create confident geometry.
 for(auto&d:liveDepth)d=float4(.4f);liveDepth[0]=float4(-1.f);snapshot();
 near(readDepth({.5f,.5f}),INVALID_RESULT);
 std::cout<<"PASS capture/decode/refresh/invalid fixtures\n";
}catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}}
'''

class FrameInputs(unittest.TestCase):
    def test_capture_ownership(self):
        self.assertEqual(len(EFFECTS),8 if TWIN else 2)
        texture_names=[]
        for fx in EFFECTS:
            root=fx.parent.parent
            header=root/'header'/('CAMERA_OBSCURA_FrameInput.fxh' if TWIN else 'OSCO_GuidedDetail_FrameInput.fxh')
            h=header.read_text(); s=fx.read_text()
            technique=s[s.index('technique '):]
            self.assertEqual(re.findall(r'\bpass\s+(\w+)',technique)[0],'CaptureFrameInputs')
            capture=block(technique,'pass CaptureFrameInputs')
            self.assertIn('ClearRenderTargets = true',capture)
            self.assertIn('VertexCount = 3',capture)
            self.assertIn('RenderTarget0',capture);self.assertIn('RenderTarget1',capture)
            self.assertIn('Format = RGBA32F',h);self.assertIn('Format = RG32F',h)
            self.assertEqual(h.count('FrameInputHasDepth'),3)
            if TWIN:
                texture_names+=re.findall(r'texture2D (\w+)\s*\{',h)
            else:
                texture_names+=re.findall(r'#define INPUT_\w+_TEX (\w+)',s)
            for p in list(root.rglob('*.fx'))+list(root.rglob('*.fxh')):
                text=p.read_text()
                if p!=header:
                    self.assertNotRegex(text,r'ReShade::(?:BackBuffer|DepthBuffer|GetLinearizedDepth)|:\s*(?:COLOR|DEPTH)\s*;')
                    self.assertNotIn('FrameInputLive',text)
                    self.assertNotIn('FrameInputHasDepth',text)
        self.assertEqual(len(texture_names),len(set(texture_names)))

    def test_shader_extracted_capture_and_reader(self):
        root=EFFECTS[0].parent.parent
        h=(root/'header'/('CAMERA_OBSCURA_FrameInput.fxh' if TWIN else 'OSCO_GuidedDetail_FrameInput.fxh')).read_text()
        valid=block(h,'bool FrameInputRawValid(')
        capture=block(h,'void FrameInputCapturePS(')
        capture='void capture(float2 uv,float4& colorOut,float2& depthOut)'+capture[capture.index('{'):]
        if TWIN:
            reader=block(h,'float CAMERA_OBSCURA_FrameDepth(').replace('.rg','.rg()')
            reference=reader.replace('CAMERA_OBSCURA_FrameDepth(', 'reference(')
            # Sample a complete reference raw-depth image through the same LINEAR policy.
            reference=reference.replace('CAMERA_OBSCURA_FrameDepthSampler','2')
            reference=reference.replace('float2 encoded = tex2Dlod(2, float4(texcoord, 0, 0)).rg();','''float4 saved[4];for(int k=0;k<4;k++){saved[k]=ownedDepth[k];ownedDepth[k]=float4(liveDepth[k].x,1,0,0);}
            float2 encoded=tex2Dlod(2,float4(texcoord,0,0)).rg();
            for(int k=0;k<4;k++)ownedDepth[k]=saved[k];''')
            reader+='\nfloat readDepth(float2 uv){return CAMERA_OBSCURA_FrameDepth(uv);}\n'+reference
            invalid='0.f'
        else:
            common=(root/'header/OSCO_GuidedDetail_Common.fxh').read_text()
            reader=block(common,'float OSCO_RM_LoadDepthRaw(').replace('.rg','.rg()')
            reader+='\nfloat readDepth(float2 uv){return OSCO_RM_LoadDepthRaw(uv);}\nfloat reference(float2 uv){return liveDepth[point(uv.x)+2*point(uv.y)].x;}\n'
            invalid='-1.f'
            cases=CASES.replace('near(readDepth({.5f,.5f}),INVALID_RESULT);\n std::cout', 'near(readDepth({.25f,.25f}),INVALID_RESULT);\n std::cout')
        defines='''#define BUFFER_RCP_WIDTH .5f
#define BUFFER_RCP_HEIGHT .5f
#define RESHADE_DEPTH_INPUT_X_SCALE .9f
#define RESHADE_DEPTH_INPUT_Y_SCALE 1.1f
#define RESHADE_DEPTH_INPUT_X_OFFSET .1f
#define RESHADE_DEPTH_INPUT_Y_OFFSET -.1f
#define RESHADE_DEPTH_MULTIPLIER 1.f
#define RESHADE_DEPTH_LINEARIZATION_FAR_PLANE 1000.f
'''
        with tempfile.TemporaryDirectory() as tmp:
            source=Path(tmp)/'test.cpp';binary=Path(tmp)/'test'
            source.write_text(defines+SHIM+valid+capture+reader+(CASES if TWIN else cases).replace('INVALID_RESULT',invalid))
            for config in ([],['-DRESHADE_DEPTH_INPUT_IS_REVERSED=1','-DRESHADE_DEPTH_INPUT_IS_LOGARITHMIC=1'],['-DRESHADE_DEPTH_INPUT_IS_UPSIDE_DOWN=1','-DRESHADE_DEPTH_INPUT_IS_MIRRORED=1','-DRESHADE_DEPTH_INPUT_X_PIXEL_OFFSET=1','-DRESHADE_DEPTH_INPUT_Y_PIXEL_OFFSET=-1']):
                compiled=subprocess.run(['c++','-std=c++17',*config,str(source),'-o',str(binary)],capture_output=True,text=True)
                self.assertEqual(compiled.returncode,0,compiled.stderr)
                result=subprocess.run([str(binary)],capture_output=True,text=True)
                self.assertEqual(result.returncode,0,result.stdout+result.stderr)

if __name__=='__main__':unittest.main()
