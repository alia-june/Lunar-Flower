#!/usr/bin/env python3
"""Fail-closed mutation checks of selected output-path invariants."""
from pathlib import Path
import json, shutil, subprocess, tempfile
ROOT=Path(__file__).resolve().parents[1]
MODULE=Path('reshade-shaders/Shaders/lunar_flower_luminal_ray_ao')
MATH=MODULE/'api/LUNAR_FLOWER_LuminalRayMath.fxh'
FX=MODULE/'effects/LUNAR_FLOWER_LuminalRayAO.fx'
mutations=[
 ('ignore_overall_strength',FX,'rawShadow * saturate(LuminalRayAO_OverallStrength)','rawShadow * (1.0 + 0.0 * LuminalRayAO_OverallStrength)','default strength retains seventy percent'),
 ('omit_strength_saturation',FX,'rawShadow * saturate(LuminalRayAO_OverallStrength)','rawShadow * LuminalRayAO_OverallStrength','overall strength interpolates source output'),
 ('scale_raw_diagnostic',FX,'return float4(rawShadow.xxx, 1.0);','return float4(rawShadow.xxx * saturate(LuminalRayAO_OverallStrength), 1.0);','raw shadow invariant under overall strength'),
 ('erase_unknown_sentinel',MATH,'if (observedWeight <= 0.000001) return -1.0;','if (observedWeight <= 0.000001) return 0.0;','unavailable ray sentinel'),
 ('scale_by_support',MATH,'return saturate(weightedLight / observedWeight);','return saturate(weightedLight / observedWeight) * saturate(observedWeight);','support does not scale brightness'),
 ('clamp_shadow',MATH,'return 1.0 - saturate(rayBrightness);','return min(0.45, 1.0 - saturate(rayBrightness));','black ray is full shadow'),
 ('invert_brightness',MATH,'return 1.0 - saturate(rayBrightness);','return saturate(rayBrightness);','black ray is full shadow'),
 ('reinstate_geometry_gate',FX,'LuminalRayAO_Enabled && direction.z > 0.5 ? rawShadow * saturate(LuminalRayAO_OverallStrength) : 0.0','LuminalRayAO_Enabled && direction.z > 0.5 && evidence.y > 0.0 ? rawShadow * saturate(LuminalRayAO_OverallStrength) : 0.0','valid light ray shades without geometric obstruction'),
 ('discard_composite',FX,'return float4(source.rgb * (1.0 - darkening), source.a);','return source;','default strength retains seventy percent'),
 ('restore_absolute_depth_gap',MATH,'max(expectedDepth - sampleDepth, 0.0) / max(receiverDepth, 0.000001)','max(expectedDepth - sampleDepth, 0.0) / (1.0 + receiverDepth * 0.0)','low normalized depth geometry produces visible output'),
 ('unanchor_cue',FX,'if (sampleStep == anchorSlot) scheduledDistance = anchorDistance;','if (sampleStep == anchorSlot) scheduledDistance += anchorDistance * 0.0;','thin cue intersection receives an anchored march sample'),
 ('erase_clay_fade',FX,'float shadow = saturate(shadowFade);','float shadow = 0.0 * saturate(shadowFade);','clay uses direct endpoint fade'),
 ('erase_clay_backdrop',FX,'if (valid < 0.5 || CAMERA_OBSCURA_DepthConfidence(depth) < 0.5)\n        return float4(saturate(LuminalRayAO_ClayBackground), alpha);\n    // The ray-driven','if (valid < 0.5 || CAMERA_OBSCURA_DepthConfidence(depth) < 0.5)\n        return float4(saturate(LuminalRayAO_ClayBackground) * 0.0, alpha);\n    // The ray-driven','invalid depth neutral clay backdrop'),
 ('erase_form_diagnostic',MATH,'return 0.42 + 0.58 * saturate(normalKeyAgreement);','return 0.42 + 0.0 * saturate(normalKeyAgreement);','clay form study reconstructs tilt'),
 ('dead_technique_diagnostic',FX,'return float4(1.0, 0.0, 1.0, 1.0);','return float4(0.0, 0.0, 0.0, 1.0);','forced output proves technique path'),
]
results=[]
for name,relative,before,after,expected in mutations:
    with tempfile.TemporaryDirectory() as tmp:
        candidate=Path(tmp)/'candidate'
        shutil.copytree(ROOT,candidate,ignore=shutil.ignore_patterns('evidence','__pycache__'))
        (candidate/'evidence').mkdir()
        target=candidate/relative
        source=target.read_text()
        assert source.count(before)==1,name
        target.write_text(source.replace(before,after))
        run=subprocess.run(['python3','tests/run_validation.py'],cwd=candidate,capture_output=True,text=True)
        combined=run.stdout+run.stderr
        found=run.returncode!=0 and expected in combined
        print(name,'DETECTED' if found else 'NOT DETECTED',flush=True)
        if not found:raise SystemExit(combined)
        results.append({'mutation':name,'status':'DETECTED','assertion':expected})
(ROOT/'evidence/MUTATIONS.json').write_text(json.dumps({'status':'PASS','mutations':results},indent=2)+'\n')
