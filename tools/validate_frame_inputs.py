#!/usr/bin/env python3
"""Validate owned input candidates with an external ReShade FX frontend.

The frontend emits SM5 HLSL. This does not run FXC/DXC or execute on a GPU.
Framework includes and frontend binary deliberately remain external.
"""
from pathlib import Path
import argparse, json, re, subprocess
from concurrent.futures import ThreadPoolExecutor
from test_frame_inputs import ROOT, TWIN, EFFECTS, block

def compact(s):
    return re.sub(r'\s+','',re.sub(r'//[^\n]*|/\*[\s\S]*?\*/','',s))

def validate_depth_adapter(framework):
    ref=block((framework/'ReShade.fxh').read_text(),'float GetLinearizedDepth(')
    for fx in EFFECTS:
        h=(fx.parent.parent/'header/CAMERA_OBSCURA_FrameInput.fxh').read_text()
        adapter=block(h,'float CAMERA_OBSCURA_FrameDepth(')
        adapter=adapter.replace('CAMERA_OBSCURA_FrameDepth(', 'GetLinearizedDepth(')
        start=adapter.index('float2 encoded =');end=adapter.index('float depth = encoded.x * RESHADE_DEPTH_MULTIPLIER;')+len('float depth = encoded.x * RESHADE_DEPTH_MULTIPLIER;')
        adapter=adapter[:start]+'float depth = tex2Dlod(DepthBuffer, float4(texcoord, 0, 0)).x * RESHADE_DEPTH_MULTIPLIER;'+adapter[end:]
        if compact(adapter)!=compact(ref):
            raise ValueError('Depth adapter differs from supplied ReShade helper: '+str(fx))

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--frontend',required=True,type=Path)
    parser.add_argument('--framework',required=True,type=Path)
    parser.add_argument('--output',required=True,type=Path)
    args=parser.parse_args()
    if TWIN:validate_depth_adapter(args.framework)
    jobs=[]
    for fx in EFFECTS:
        configs=[('default',[]),('aligned-log-reversed',['RESHADE_DEPTH_INPUT_IS_UPSIDE_DOWN=1','RESHADE_DEPTH_INPUT_IS_MIRRORED=1','RESHADE_DEPTH_INPUT_IS_REVERSED=1','RESHADE_DEPTH_INPUT_IS_LOGARITHMIC=1','RESHADE_DEPTH_INPUT_X_SCALE=0.9','RESHADE_DEPTH_INPUT_Y_SCALE=1.1','RESHADE_DEPTH_INPUT_X_PIXEL_OFFSET=2','RESHADE_DEPTH_INPUT_Y_PIXEL_OFFSET=-1']),('normal-offset',['RESHADE_DEPTH_INPUT_IS_REVERSED=0','RESHADE_DEPTH_INPUT_X_OFFSET=0.01','RESHADE_DEPTH_INPUT_Y_OFFSET=-0.01'])]
        if fx.stem.endswith(('SpokeLab','ProviderPerf')):
            prefix='LUNAR_FLOWER_TLSL' if fx.stem.endswith('SpokeLab') else 'LUNAR_FLOWER_TLPP'
            configs += [('runtime-32-uncached',[prefix+'_COMPILED_PROVIDER=-1',prefix+'_DDA_STEPS=32',prefix+'_MARCH_STEPS=32',prefix+'_CACHE_FIRST_LIGHT=0'])]
        for label,defs in configs:jobs.append((fx,label,defs))
    def run(job):
        fx,label,defs=job
        result=subprocess.run([str(args.frontend),str(fx),str(args.framework),*defs],capture_output=True,text=True)
        return {'effect':fx.relative_to(ROOT).as_posix(),'configuration':label,'definitions':defs,'passed':result.returncode==0,'output':(result.stdout+result.stderr).strip()}
    results=list(ThreadPoolExecutor(4).map(run,jobs))
    report={'scope':'ReShade 6.7.3 FX frontend and SM5 HLSL generation','native_dxbc_dxil_compile':False,'gpu_execution':False,'gpu_performance_measured':False,'frame_generation_tested':False,'depth_adapter_matches_supplied_ReShade_helper':True if TWIN else 'OSCO decoder unchanged','results':results}
    args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_text(json.dumps(report,indent=2)+'\n')
    failed=[r for r in results if not r['passed']]
    for r in failed:print(r['effect'],r['configuration'],r['output'])
    print(f"{len(results)-len(failed)}/{len(results)} FX frontend configurations passed; no native/GPU test.")
    return bool(failed)
if __name__=='__main__':raise SystemExit(main())
