#!/usr/bin/env python3
"""Fail-closed mutation checks of selected output-path invariants."""
from pathlib import Path
import json, shutil, subprocess, tempfile
from concurrent.futures import ThreadPoolExecutor
ROOT=Path(__file__).resolve().parents[1]
MODULE=Path('reshade-shaders/Shaders/lunar_flower_luminal_ray_ao')
MATH=MODULE/'api/LUNAR_FLOWER_LuminalRayMath.fxh'
FX=MODULE/'effects/LUNAR_FLOWER_LuminalRayAO.fx'
mutations=[
 ('omit_feather',FX,'float filteredDelta = centerDelta + saturate(LuminalRayAO_FeatherStrength) * (averagedDelta - centerDelta);','float filteredDelta = centerDelta + 0.0 * averagedDelta;','same-surface neutral neighbors taper admitted correction'),
 ('erase_feather_depth_gate',FX,'float depthWeight = LuminalRayAO_FeatherWeight(depthGap, clamp(LuminalRayAO_FeatherDepthTolerance, 0.0001, 0.02));','float depthWeight = 1.0 + 0.0 * (depthGap + LuminalRayAO_FeatherDepthTolerance);','depth discontinuity prevents feather bleed'), 
 ('remove_feather_luma_gate',FX,'float lightWeight = LuminalRayAO_FeatherWeight(abs(tapEvidence.z - primary), 0.15);','float lightWeight = 1.0;','primary luminance discontinuity prevents feather bleed'),
 ('remove_feather_direction_gate',FX,'float weight = depthWeight * lightWeight * angularWeight;','float weight = depthWeight * lightWeight + 0.0 * angularWeight;','opposed heading prevents feather bleed'),
 ('allow_opposing_delta',FX,'if (tapDelta * centerDelta < 0.0) tapDelta = 0.0;','if (tapDelta * centerDelta < 0.0) tapDelta = tapDelta;','opposite correction cannot reverse receiver sign'),
 ('ignore_feather_neutral_receiver',FX,'rawShadow != candidateShadow && evidence.z >= 0.0','evidence.z >= 0.0','zero receiver admission stays zero without reads'),

 ('ignore_application_gain',FX,'return saturate(rawShadow + boundedGain * (candidateShadow - rawShadow));','return candidateShadow;','gain four magnifies actual nonclipped correction fourfold'),
 ('amplify_base_instead_of_correction',FX,'rawShadow + boundedGain * (candidateShadow - rawShadow)','boundedGain * candidateShadow','gain four magnifies actual nonclipped correction fourfold'),
 ('remove_application_clamp',FX,'return saturate(rawShadow + boundedGain * (candidateShadow - rawShadow));','return rawShadow + boundedGain * (candidateShadow - rawShadow);','clipping view reports bounded correction'),
 ('erase_gain_limit',FX,'float boundedGain = clamp(gain, 0.0, 8.0);','float boundedGain = gain;','application gain parameter is bounded'),
 ('ignore_unit_identity',FX,'if (boundedGain == 1.0) return candidateShadow;','if (boundedGain == 1.0) return rawShadow;','coherent transition reclaims near detail through one fade'),
 ('invert_applied_fade_delta',FX,'float fadeDifference = originalFade - candidateFade;','float fadeDifference = candidateFade - originalFade;','applied fade view isolates receiver luminance'),
 ('invert_clipping_polarity',FX,'return float4(1.0 - retained, retained, 1.0, 1.0);','return float4(retained, 1.0 - retained, 1.0, 1.0);','unclipped requested correction is fully retained'),

 ('erase_endpoint_range',FX,'clamp(fittedEndpoint, minimumLight, maximumLight)','fittedEndpoint','bounded endpoint matches independent weighted regression'),
 ('reverse_fit_slope',FX,'transitionLight - (covariance / variance) * leftDistance','transitionLight + (covariance / variance) * leftDistance','coherent transition reclaims near detail through one fade'),
 ('erase_agreement_gate',FX,'agreement >= 0.5 &&','agreement >= 0.0 &&','weak trend magnitude rejects endpoint'),
 ('erase_endpoint_direction_gate',FX,'if ((endpointRecord.x - primary) * observedTransition > 0.00000001)','if (false)','contradictory endpoint rejects'),
 ('reintroduce_agreement_attenuation',FX,'float blend = saturate(maximumShare);','float blend = saturate(maximumShare) * saturate(agreement);','agreement is admission not additional attenuation'),

 ('discard_one_ray_candidate',FX,'        selectedShadow = LuminalRayAO_ApplicationShadow(rawShadow, feathered.x, LuminalRayAO_ConcordanceApplicationGain);','        selectedShadow = rawShadow + feathered.x * 0.0;','coherent transition reclaims near detail through one fade'),
 ('reverse_distance_profile',FX,'transitionLight - covariance / rightDistance','transitionLight + covariance / rightDistance','complementary distance profiles reconstruct primary brightness'),
 ('ignore_local_cross',FX,'completeCross > 0.5 && separation > 0.000001','completeCross >= 0.0 && separation > 0.000001','missing cross rejects'),
 ('admit_conflicting_trends',FX,'if (observedTransition * predictedTransition <= 0.0)','if (false)','opposed local and observed transitions abstain'),
 ('erase_mass_gate',FX,'nearShare >= 0.05 && nearShare <= 0.95','nearShare >= 0.0 && nearShare <= 1.0','insufficient profile mass rejects endpoint'),
 ('erase_authority',FX,'float blend = saturate(maximumShare);','float blend = 1.0 + 0.0 * maximumShare;','zero share preserves primary in direct law'),
 ('invert_final_delta',FX,'float difference = CAMERA_OBSCURA_Luma(source.rgb * (1.0 - candidateFade)) -\n        CAMERA_OBSCURA_Luma(source.rgb * (1.0 - originalFade));','float difference = CAMERA_OBSCURA_Luma(source.rgb * (1.0 - originalFade)) -\n        CAMERA_OBSCURA_Luma(source.rgb * (1.0 - candidateFade));','one-ray difference equals applied rendered luminance'),
 ('force_identical_pair',FX,'rightSide ? candidateFade : originalFade','originalFade + 0.0 * candidateFade','one-ray same-frame copies match real composites'),

 ('ignore_scene_toggle_reference',FX,'bool apply = LuminalRayAO_SceneAware && LuminalRayAO_Enabled','bool apply = LuminalRayAO_Enabled','scene-aware off skips reference and lookup'),
 ('use_absolute_receiver_tone',MATH,'return saturate((receiverLight - reference.x) / span);','return saturate(receiverLight);','relative tonal guidance affine invariant'),
 ('remove_tonal_end_protection',MATH,'return saturate(4.0 * position * (1.0 - position)) * rangeSupport;','return rangeSupport;','relative highlight and shadow protect'),
 ('overstate_narrow_scene_support',MATH,'float rangeSupport = saturate((reference.z - reference.x) / 0.02);','float rangeSupport = 1.0;','low contrast variation does not gain full authority'),
 ('force_outlier_upper_anchor',FX,'float upper = min(highest, mean + 2.0 * spread);','float upper = highest;','sparse outlier limits scene upper anchor'),
 ('discard_scene_applied_guide',FX,'darkening *= LuminalRaySceneGuide(rank, reference);','darkening *= 1.0 + 0.0 * LuminalRaySceneGuide(rank, reference);','scene guide proportionally modulates applied shading'),
 ('admit_flat_scene_coordinate',MATH,'span > 0.000001','span >= 0.0','flat scene has no resolved tonal guidance'),
 ('run_reference_at_zero_strength',FX,'bool apply = LuminalRayAO_SceneAware && LuminalRayAO_Enabled && LuminalRayAO_OverallStrength > 0.0 &&','bool apply = LuminalRayAO_SceneAware && LuminalRayAO_Enabled && LuminalRayAO_OverallStrength >= 0.0 &&','zero strength skips scene work for final'),
 ('discard_weight_view_gain',FX,'signal = gain * signal / (1.0 + (gain - 1.0) * signal);','signal = gain * signal / (gain + 0.0 * signal);','diagnostic metric display encoding'),
 ('clip_weight_view_gain',FX,'signal = gain * signal / (1.0 + (gain - 1.0) * signal);','signal = saturate(gain * signal);','diagnostic metric display encoding'),
 ('leak_weight_gain_to_all_diagnostics',FX,'if (LuminalRayAO_View == 30)\n        {','if (LuminalRayAO_View >= 28)\n        {','diagnostic metric display encoding'),
 ('discard_mean_distance',FX,'meanDistance += (weight / observedWeight) * distanceDelta;','meanDistance += 0.0 * (weight / observedWeight) * distanceDelta;','admitted distance normalized by reach'),
 ('erase_distance_variance',FX,'weightedDistanceM2 += weight * distanceDelta * (fractionalDistance - meanDistance);','weightedDistanceM2 += 0.0 * weight * distanceDelta * (fractionalDistance - meanDistance);','witness reduction matches raw diagnostic metric'),
 ('use_depth_coverage_as_weight',FX,'observedWeight / 16.0, 1.0);','coverage / 16.0, 1.0);','default gain exposes weak admitted weight'),
 ('reverse_blocker_partition',FX,'if (block > 0.0)','if (block < 0.0)','valid black blocker brightness'),
 ('invert_blocker_weight_share',FX,'blockerWeight / observedWeight, 1.0);','nonblockerWeight / observedWeight, 1.0);','zero blocker share is valid'),
 ('admit_absent_blocker_mean',FX,'if (LuminalRayAO_View == 31 && partition.x >= 0.0)','if (LuminalRayAO_View == 31)','absent blocker category is not black brightness'),
 ('reverse_affine_prediction',FX,'float prediction = projectedDerivative * meanDistancePixels;','float prediction = -projectedDerivative * meanDistancePixels;','affine prediction matches observed contrast'),
 ('admit_incomplete_prediction',FX,'if (complete < 0.5) return;','if (complete < -1.0) return;','incomplete neighborhood rejects affine concordance'),
 ('invert_concordance_residual',FX,'prediction : observedContrast - prediction;','prediction : prediction - observedContrast;','signed residual preserves scale conflict'),
 ('erase_metric_validity_color',FX,'return float4(signal, signal, 1.0, 1.0);\n    }\n    float centerDepth','return float4(signal, signal, 0.0, 1.0);\n    }\n    float centerDepth','diagnostic validity visible'),
 ('erase_corner_contribution',MATH,'cardinalDifference * cardinalWeight + cornerDifference','cardinalDifference * cardinalWeight + cornerDifference * 0.0','neighborhood depth ramp preserves magnitude'),
 ('admit_missing_corner',FX,'float completeNeighborhood = east.z * west.z * south.z * north.z *\n            northeast.z * northwest.z * southeast.z * southwest.z;','float completeNeighborhood = east.z * west.z * south.z * north.z *\n            (1.0 + 0.0 * (northeast.z * northwest.z * southeast.z * southwest.z));','missing corner invalidates neighborhood but not cross'),
 ('swap_neighborhood_field',FX,'if (LuminalRayAO_View == 24 || LuminalRayAO_View == 26)','if (LuminalRayAO_View == 25 || LuminalRayAO_View == 27)','neighborhood depth ramp preserves angle'),
 ('reverse_depth_heading',FX,'float2 depthDifference = float2(west.x - east.x, north.x - south.x) / max(receiverDepth, 0.000001);\n            evidenceOut','float2 depthDifference = float2(east.x - west.x, south.x - north.x) / max(receiverDepth, 0.000001);\n            evidenceOut','depth gradient heading matches analytic truth'),
 ('reverse_light_heading',FX,'float2 lightDifference = float2(east.y - west.y, south.y - north.y);','float2 lightDifference = float2(west.y - east.y, north.y - south.y);','luminance gradient heading matches independent analytic truth'),
 ('admit_missing_cross',MATH,'if (completeCross < 0.5) return float4(0.0, 0.0, 0.0, 0.0);','if (completeCross < -1.0) return float4(0.0, 0.0, 0.0, 0.0);','incomplete cross cannot assert geometry heading'),
 ('swap_angular_views',FX,'if (LuminalRayAO_View == 20 || LuminalRayAO_View == 22)','if (LuminalRayAO_View == 21 || LuminalRayAO_View == 23)','depth gradient heading matches analytic truth'),
 ('run_march_for_unweighted_heading',FX,'if (LuminalRayAO_View == 10 || LuminalRayAO_View == 19) return;','if (LuminalRayAO_View == 10) return;','selected heading diagnostic no march'),
 ('ignore_overall_strength',FX,'shadow * saturate(LuminalRayAO_OverallStrength)','shadow * (1.0 + 0.0 * LuminalRayAO_OverallStrength)','default strength retains seventy percent'),
 ('omit_strength_saturation',FX,'shadow * saturate(LuminalRayAO_OverallStrength)','shadow * LuminalRayAO_OverallStrength','overall strength interpolates source output'),
 ('scale_raw_diagnostic',FX,'return float4(rawShadow.xxx, 1.0);','return float4(rawShadow.xxx * saturate(LuminalRayAO_OverallStrength), 1.0);','raw shadow invariant under overall strength'),
 ('erase_unknown_sentinel',MATH,'if (observedWeight <= 0.000001) return -1.0;','if (observedWeight <= 0.000001) return 0.0;','unavailable ray sentinel'),
 ('scale_by_support',MATH,'return saturate(weightedLight / observedWeight);','return saturate(weightedLight / observedWeight) * saturate(observedWeight);','support does not scale brightness'),
 ('clamp_shadow',MATH,'return 1.0 - saturate(rayBrightness);','return min(0.45, 1.0 - saturate(rayBrightness));','black ray is full shadow'),
 ('invert_brightness',MATH,'return 1.0 - saturate(rayBrightness);','return saturate(rayBrightness);','black ray is full shadow'),
 ('reinstate_geometry_gate',FX,'float selectedShadow = rawShadow;','float selectedShadow = evidence.y > 0.0 ? rawShadow : 0.0;','valid light ray shades without geometric obstruction'),
 ('discard_composite',FX,'return float4(source.rgb * (1.0 - darkening), source.a);','return source;','default strength retains seventy percent'),
 ('restore_absolute_depth_gap',MATH,'max(expectedDepth - sampleDepth, 0.0) / max(receiverDepth, 0.000001)','max(expectedDepth - sampleDepth, 0.0) / (1.0 + receiverDepth * 0.0)','low normalized depth geometry produces visible output'),
 ('unanchor_cue',FX,'if (sampleStep == anchorSlot) scheduledDistance = anchorDistance;','if (sampleStep == anchorSlot) scheduledDistance += anchorDistance * 0.0;','thin cue intersection receives an anchored march sample'),
 ('erase_clay_fade',FX,'float shadow = saturate(shadowFade);','float shadow = 0.0 * saturate(shadowFade);','clay uses direct endpoint fade'),
 ('erase_clay_backdrop',FX,'if (valid < 0.5 || CAMERA_OBSCURA_DepthConfidence(depth) < 0.5)\n        return float4(saturate(LuminalRayAO_ClayBackground), alpha);\n    // The ray-driven','if (valid < 0.5 || CAMERA_OBSCURA_DepthConfidence(depth) < 0.5)\n        return float4(saturate(LuminalRayAO_ClayBackground) * 0.0, alpha);\n    // The ray-driven','invalid depth neutral clay backdrop'),
 ('erase_form_diagnostic',MATH,'return 0.42 + 0.58 * saturate(normalKeyAgreement);','return 0.42 + 0.0 * saturate(normalKeyAgreement);','clay form study reconstructs tilt'),
 ('dead_technique_diagnostic',FX,'return float4(1.0, 0.0, 1.0, 1.0);','return float4(0.0, 0.0, 0.0, 1.0);','forced output proves technique path'),
]
def execute_mutation(item):
    name,relative,before,after,expected=item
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
        return {'mutation':name,'status':'DETECTED','assertion':expected}
# Independent temporary candidates; preserve declaration order in the receipt.
with ThreadPoolExecutor(max_workers=6) as pool:
    results=list(pool.map(execute_mutation,mutations))
(ROOT/'evidence/MUTATIONS.json').write_text(json.dumps({'status':'PASS','mutations':results},indent=2)+'\n')
