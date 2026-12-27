#!/usr/bin/env python3
"""Exercise extracted FX traversal and display functions with synthetic inputs."""
from pathlib import Path
import re, json, subprocess, tempfile, hashlib
ROOT=Path(__file__).resolve().parents[1]
MODULE=ROOT/'reshade-shaders/Shaders/lunar_flower_luminal_ray_ao'
EFFECT=MODULE/'effects/LUNAR_FLOWER_LuminalRayAO.fx'
source=EFFECT.read_text()
# Guard the reserved HLSL declaration regression from the retired secondary experiment.
sanitized=re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"', ' ', source, flags=re.S)
assert not re.search(r'\b(?:float|half|double|int|uint|bool)(?:[1-4](?:x[1-4])?)?\s+(point|line|triangle|lineadj|triangleadj|sample|centroid|linear|nointerpolation|noperspective|precise|pass|technique|register|packoffset|groupshared|shared|namespace|export)\b', sanitized)

atomic=(MODULE/'header/CAMERA_OBSCURA_AtomicCommon.fxh').read_text()
def extract(text,name):
    m=re.search(r'^\w+\s+'+re.escape(name)+r'\s*\(',text,re.M)
    assert m,name
    brace=text.index('{',m.end()); level=1;i=brace+1
    while level:
        level+=(text[i]=='{')-(text[i]=='}');i+=1
    return text[m.start():i]
parts=[re.search(r'^#define CAMERA_OBSCURA_MARCH_STEP_JITTER_STRENGTH .+$',atomic,re.M).group(0)]
for name in ['CAMERA_OBSCURA_SafeRcp','CAMERA_OBSCURA_StableNoise01','CAMERA_OBSCURA_Luma','CAMERA_OBSCURA_DepthConfidence','CAMERA_OBSCURA_HitConfidence']:
    parts.append(extract(atomic,name))
for name in ['LuminalRayAO_ConcordanceApply','LuminalRayAO_ConcordanceInspect','LuminalRayAO_Inside','LuminalRayAO_Probe','LuminalRayAO_Direction','LuminalRayAO_LocalTangent','LuminalRayAO_March',
             'LuminalRayAO_Concordance','LuminalRayAO_TracePS','LuminalRayAO_DirectionColor','LuminalRayAO_ClayPosition','LuminalRayAO_ClayTangent','LuminalRayAO_ClayNormal','LuminalRayAO_Clay','LuminalRayAO_ClayFormStudy','LuminalRayAO_FeatherWeight','LuminalRayAO_FeatherTap','LuminalRayAO_FeatherActive','LuminalRayAO_FeatherShadow','LuminalRayAO_ApplicationShadow','LuminalRayAO_ApplyFade','LuminalRayAO_ConcordancePair','LuminalRayAO_DisplayPS']:
    parts.append(extract(source,name))
if 'float4 LuminalRayAO_SceneReferencePS(' in source:
    parts.insert(8, extract(source,'LuminalRayAO_SceneReferencePS'))
body='\n\n'.join(parts)
# Host-only witness hook: copy admitted observations before the new accumulators.
# Never modify sample selection, weights, or the candidate FX file.
observation_anchor = '            observedWeight += weight;'
assert body.count(observation_anchor) == 1
body = body.replace(observation_anchor, observation_anchor +
    '\n            witnessObservation(light, weight, distancePixels, block);')

# Translate only HLSL vector swizzles, semantics and output references, not algorithms.
body=re.sub(r'\s*:\s*(SV_Position|TEXCOORD|SV_Target[0-9]*)\b','',body)
body=body.replace('out float4 ','float4& ').replace('[loop]','')
body=body.replace('directionOut.xy = direction;', 'directionOut.x = direction.x; directionOut.y = direction.y;')
body=body.replace('darkening.xxx','float3(darkening, darkening, darkening)').replace('displayDepth.xxx','float3(displayDepth, displayDepth, displayDepth)')
for scalar in ('rawShadow','observed','brightness','magnitude'):
    body=body.replace(scalar+'.xxx',f'float3({scalar}, {scalar}, {scalar})')
body=re.sub(r'\.(rgb|xy|xxx|yyy|zzz|www)\b',r'.\1()',body)
with tempfile.TemporaryDirectory() as tmp:
    p=Path(tmp);(p/'extracted.hpp').write_text(body)
    exe=p/'fixture'
    comp=subprocess.run(['g++','-std=c++17','-fsingle-precision-constant','-O2','-Wall','-Wextra','-Werror',
        '-Wno-unused-parameter','-I',str(p),'-I',str(MODULE/'api'),str(ROOT/'tests/fixture.cpp'),'-o',str(exe)],
        capture_output=True,text=True)
    if comp.returncode:raise SystemExit(comp.stderr)
    run=subprocess.run([str(exe)],capture_output=True,text=True)
    if run.returncode:raise SystemExit(run.stdout+run.stderr)
    print(run.stdout,end='')
    cases=json.loads(run.stdout)
# Audit structural properties and dependency closure separately.
assert len(re.findall(r'\bfor\s*\(',extract(source,'LuminalRayAO_March')))==1
assert len(re.findall(r'\bfor\s*\(',source))==2
assert 'sceneSample < 1024' in extract(source,'LuminalRayAO_SceneReferencePS')
assert 'for (int sampleStep = 0; sampleStep < 16; ++sampleStep)' in source
assert 'if (sampleStep == anchorSlot) scheduledDistance = anchorDistance;' in source
assert 'LuminalRayAO_LocalTangent(uv, direction, receiverDepth)' in source
assert source.count('evidenceOut = LuminalRayAO_March(')==1
assert 'source.rgb * (1.0 - darkening)' in source
assert 'float rawShadow = LuminalRayShadowFade(evidence.z);' in source
assert 'shadow * saturate(LuminalRayAO_OverallStrength)' in source
assert len(re.findall(r'\btexture2D\s+',source))==3
assert 'Secondary' not in source
assert extract(source,'LuminalRayAO_FeatherShadow').count('LuminalRayAO_FeatherTap(')==4
assert extract(source,'LuminalRayAO_FeatherTap').count('tex2Dlod(')==2
assert extract(source,'LuminalRayAO_FeatherTap').count('CAMERA_OBSCURA_LoadDepth(')==1
assert 'tex2Dlod' not in extract(source,'LuminalRayAO_Concordance')
assert 'LuminalRayAO_OverallStrength' not in extract(source,'LuminalRayAO_March')
for removed in ('Strength','Coupling','Relief','MaximumDarkening','DepthFade','FadeStart','FadeEnd','ClayForm'):
    assert not re.search(r'\bLuminalRayAO_'+removed+r'\b',source),removed
assert 'LuminalRayAO_View == 16) return LuminalRayAO_Clay' in source
assert 'if (LuminalRayAO_View == 11) return float4(1.0, 0.0, 1.0, 1.0);' in source
assert 'tex2D(' not in source
passes=re.findall(r'^\s*pass (\w+)',source,re.M)
assert passes==['CaptureFrameInputs','SceneReference','SinglePrimaryMarch','Composite']
assert 'RenderTarget0 = LuminalRayAO_EvidenceTexture;' in source and 'RenderTarget1 = LuminalRayAO_DirectionTexture;' in source
seen=set()
def closure(path):
    if path in seen:return
    seen.add(path)
    for name in re.findall(r'^\s*#include "([^"]+)"',path.read_text(),re.M):
        if name=='ReShade.fxh':continue
        child=(path.parent/name).resolve()
        assert child.is_relative_to(MODULE) and child.is_file(),child
        closure(child)
closure(EFFECT)
record={'status':'PASS_EXTRACTED_CPU_AND_STATIC_ONLY','native_fx_compile':'NOT_RUN','GPU_visual_acceptance':'NOT_RUN',
        'tests':cases,'pass_order':passes,'maximum_primary_march_samples':16,'maximum_feather_neighbor_depth_reads':4,'maximum_feather_neighbor_field_reads':8,'additional_full_frame_targets':0,'secondary_traversals':0,'maximum_scene_reference_samples':1024,'include_closure':len(seen),
        'effect_sha256':hashlib.sha256(EFFECT.read_bytes()).hexdigest(),'source_revision':'6cc82b44c5b89c215fa8a055c0180eef90f57843'}
(ROOT/'evidence/VALIDATION.json').write_text(json.dumps(record,indent=2)+'\n')
print('Source structure and complete extracted CPU output path passed.')
