// SPDX-License-Identifier: MIT
// Local reductive derivative: one adaptive primary march; no bounce or spokes.
#include "ReShade.fxh"
#define CAMERA_OBSCURA_DDA_MAX_STEPS 32
#define CAMERA_OBSCURA_MARCH_MAX_STEPS 16
#include "../header/CAMERA_OBSCURA_EntryCapability.fxh"
#include "../api/LUNAR_FLOWER_LuminalRayMath.fxh"
// RGBA: raw shadow fade, geometric obstruction, ray brightness (-1 unavailable), valid march fraction. Angular-only views reuse this field for unit heading XY, magnitude Z, validity W.
texture2D LuminalRayAO_EvidenceTexture { Width = BUFFER_WIDTH; Height = BUFFER_HEIGHT; Format = RGBA16F; MipLevels = 1; };
sampler2D LuminalRayAO_EvidenceSampler { Texture = LuminalRayAO_EvidenceTexture; MinFilter = POINT; MagFilter = POINT; MipFilter = POINT; AddressU = CLAMP; AddressV = CLAMP; };
// RGBA: signed ray direction XY, valid depth, active ray.
texture2D LuminalRayAO_DirectionTexture { Width = BUFFER_WIDTH; Height = BUFFER_HEIGHT; Format = RGBA16F; MipLevels = 1; };
sampler2D LuminalRayAO_DirectionSampler { Texture = LuminalRayAO_DirectionTexture; MinFilter = POINT; MagFilter = POINT; MipFilter = POINT; AddressU = CLAMP; AddressV = CLAMP; };
// All controls have an actual consumer; no secondary transport controls.
uniform bool LuminalRayAO_Enabled < ui_label = "Enable Luminal Ray AO"; > = true;
// Composite-only mix: the ray's own illumination and shadow evidence are unchanged.
uniform float LuminalRayAO_OverallStrength < ui_type = "slider"; ui_label = "Overall Strength"; ui_min = 0.0; ui_max = 1.0; ui_step = 0.01; ui_tooltip = "Blends the unshaded image with the complete ray-driven effect."; > = 0.30;
uniform int LuminalRayAO_View < ui_type = "combo"; ui_label = "Output"; ui_items = "Final Image\0Source\0Shadow Fade (Applied %)\0Ray Shadow (Raw %)\0Geometric Obstruction\0Ray Brightness (Highlight %)\0Luminal Direction\0Shade Direction\0March Coverage\0Depth Validity\0Active Ray\0Technique Test (Magenta)\0Depth Cue Gap (100x)\0March Gap (100x)\0Depth Value Log\0Cue Admission\0Clay Maquette (Ray Fade)\0Clay Form Study (Diagnostic)\0Ray Observation Valid\0March Heading (Unweighted)\0Depth Gradient Heading\0Luminance Gradient Heading\0Depth Gradient Magnitude (100x)\0Luminance Gradient Magnitude (100x)\0Depth Neighborhood Heading\0Luminance Neighborhood Heading\0Depth Neighborhood Magnitude (100x)\0Luminance Neighborhood Magnitude (100x)\0"; > = 0;
uniform float LuminalRayAO_Reach < ui_type = "slider"; ui_label = "March Reach (px)"; ui_min = 4.0; ui_max = 32.0; > = 24.0;
uniform float LuminalRayAO_CueRadius < ui_type = "slider"; ui_label = "Local Direction Cue Radius (px)"; ui_min = 2.0; ui_max = 12.0; > = 6.0;
uniform float LuminalRayAO_RelativeBias < ui_type = "drag"; ui_label = "Relative Obstruction Bias"; ui_min = 0.000001; ui_max = 0.02; ui_step = 0.000001; > = 0.00025;
uniform float LuminalRayAO_RelativeShoulder < ui_type = "drag"; ui_label = "Relative Obstruction Shoulder"; ui_min = 0.000001; ui_max = 0.05; ui_step = 0.000001; > = 0.004;
uniform float LuminalRayAO_RaySlope < ui_type = "slider"; ui_label = "Ray Depth Slope"; ui_min = 0.0; ui_max = 1.0; > = 0.16;
uniform float LuminalRayAO_FrontBias < ui_type = "drag"; ui_label = "Luminal Interval Front Bias"; ui_min = 0.0; ui_max = 0.01; ui_step = 0.000001; > = 0.000052;
uniform float LuminalRayAO_BackThickness < ui_type = "drag"; ui_label = "Luminal Interval Back Thickness"; ui_min = 0.0; ui_max = 0.02; ui_step = 0.0001; > = 0.0035;
// Clay mode is an optional display-only style, not a light transport stage.
uniform float3 LuminalRayAO_ClayTone < ui_type = "color"; ui_category = "Clay Maquette"; ui_label = "Clay Highlight Color"; > = float3(0.74, 0.70, 0.65);
uniform float3 LuminalRayAO_ClayShadow < ui_type = "color"; ui_category = "Clay Maquette"; ui_label = "Clay Shadow Color"; > = float3(0.12, 0.11, 0.10);
uniform float3 LuminalRayAO_ClayBackground < ui_type = "color"; ui_category = "Clay Maquette"; ui_label = "Invalid Depth Background"; > = float3(0.14, 0.15, 0.16);
uniform float LuminalRayAO_ClayFov < ui_type = "slider"; ui_category = "Clay Maquette"; ui_label = "Approximate Vertical FOV"; ui_min = 30.0; ui_max = 120.0; ui_step = 1.0; > = 60.0;
bool LuminalRayAO_Inside(float2 uv)
{
    // Explicitly reject screen exits instead of admitting clamped edge pixels.
    return uv.x >= 0.0 && uv.x <= 1.0 && uv.y >= 0.0 && uv.y <= 1.0;
}
// XY = depth and luminance; Z = valid depth. Unavailable has no direction vote.
float3 LuminalRayAO_Probe(float2 uv, float centerDepth, float centerLight)
{
    if (!LuminalRayAO_Inside(uv)) return float3(centerDepth, centerLight, 0.0);
    float depth = CAMERA_OBSCURA_LoadDepth(uv);
    if (CAMERA_OBSCURA_DepthConfidence(depth) < 0.5) return float3(centerDepth, centerLight, 0.0);
    float light = CAMERA_OBSCURA_Luma(tex2Dlod(CAMERA_OBSCURA_FrameColorSampler, float4(uv, 0.0, 0.0)).rgb);
    return float3(depth, light, 1.0);
}
float2 LuminalRayAO_Direction(float4 foreground, float2 gradient)
{
    // Select the strongest actual sampled depth cue, not a blended ray aimed
    // between two distinct occluders. A ray is still required to validate it.
    float peak = max(max(foreground.x, foreground.y), max(foreground.z, foreground.w));
    if (peak > 0.000001)
    {
        if (foreground.x == peak) return float2(1.0, 0.0);
        if (foreground.y == peak) return float2(-1.0, 0.0);
        if (foreground.z == peak) return float2(0.0, 1.0);
        return float2(0.0, -1.0);
    }
    // A local light gradient is a seed; the march must observe valid light.
    if (length(gradient) > 0.0001) return normalize(gradient);
    return float2(0.0, 0.0);
}
float LuminalRayAO_LocalTangent(float2 uv, float2 direction, float centerDepth)
{
    // Two one-pixel measurements on the chosen line establish its tangent.
    // The distant direction cue does not define away its own obstruction.
    float2 offset = direction * CAMERA_OBSCURA_PixelSize();
    float2 negativeUv = uv - offset;
    float2 positiveUv = uv + offset;
    float negative = LuminalRayAO_Inside(negativeUv) ? CAMERA_OBSCURA_LoadDepth(negativeUv) : 0.0;
    float positive = LuminalRayAO_Inside(positiveUv) ? CAMERA_OBSCURA_LoadDepth(positiveUv) : 0.0;
    return LuminalRayDerivative(negative, centerDepth, positive,
        CAMERA_OBSCURA_DepthConfidence(negative), CAMERA_OBSCURA_DepthConfidence(positive));
}
float4 LuminalRayAO_March(float2 uv, float2 direction, float receiverDepth, float tangentDerivative, float anchorDistance)
{
    // This is the only traversal loop in the effect.
    float reach = clamp(LuminalRayAO_Reach, 4.0, 32.0);
    float2 pixel = CAMERA_OBSCURA_PixelSize();
    float stepDistance = reach / 16.0;
    float depthPerPixel = max(LuminalRayAO_RaySlope, 0.0) * (pixel.x + pixel.y) * 0.5;
    float jitter = CAMERA_OBSCURA_StableNoise01(floor(uv / pixel) + float2(1.0, 1.37)) *
        saturate(CAMERA_OBSCURA_MARCH_STEP_JITTER_STRENGTH);
    // Replace the nearest scheduled march sample with the exact cue radius.
    // No extra sample or ray: thin selected geometry can no longer fall between samples.
    int anchorSlot = min(max((int)floor(anchorDistance / stepDistance - jitter + 0.5) - 1, 0), 15);
    float previousRayDepth = receiverDepth;
    float previousSceneDepth = receiverDepth;
    float previousDistance = 0.0;
    float previousSlope = tangentDerivative;
    float previousValid = 1.0;
    float peakRelativeGap = 0.0;
    float obstruction = 0.0;
    float weightedLight = 0.0;
    float observedWeight = 0.0;
    float coverage = 0.0;
    [loop]
    for (int sampleStep = 0; sampleStep < 16; ++sampleStep)
    {
        // Keep the original coarse jittered march placement and fixed sample denominator.
        float sampleIndex = (float)(sampleStep + 1) + jitter;
        float scheduledDistance = sampleIndex * stepDistance;
        if (sampleStep == anchorSlot) scheduledDistance = anchorDistance;
        float2 sampleUv = uv + direction * scheduledDistance * pixel;
        if (!LuminalRayAO_Inside(sampleUv)) break;
        float2 offsetPixels = (sampleUv - uv) / pixel;
        float distancePixels = length(offsetPixels);
        if (distancePixels > reach) break;
        float rayDepth = receiverDepth + depthPerPixel * distancePixels;
        float lower = min(previousRayDepth, rayDepth) - max(LuminalRayAO_FrontBias, 0.0);
        float upper = max(previousRayDepth, rayDepth) + max(LuminalRayAO_BackThickness, 0.0);
        previousRayDepth = rayDepth;
        float sceneDepth = CAMERA_OBSCURA_LoadDepth(sampleUv);
        // Invalid depth and self hits must not become shade evidence.
        if (CAMERA_OBSCURA_DepthConfidence(sceneDepth) < 0.5)
        {
            // A missing interval cannot establish a discontinuity.
            previousValid = 0.0;
            continue;
        }
        if (distancePixels <= 1.5) continue;
        coverage += 1.0;
        // Independently compare with the receiver tangent and the previous
        // valid segment's trend. A smooth sloped plane stays near zero in both.
        float tangent = receiverDepth + tangentDerivative * distancePixels;
        float relativeGap = LuminalRayRelativeGap(tangent, sceneDepth, receiverDepth);
        if (previousValid > 0.5)
        {
            float segmentLength = max(distancePixels - previousDistance, 0.000001);
            float predictedDepth = previousSceneDepth + previousSlope * segmentLength;
            relativeGap = max(relativeGap, LuminalRayRelativeGap(predictedDepth, sceneDepth, receiverDepth));
            previousSlope = (sceneDepth - previousSceneDepth) / segmentLength;
        }
        else previousSlope = tangentDerivative;
        previousDistance = distancePixels;
        previousSceneDepth = sceneDepth;
        previousValid = 1.0;
        peakRelativeGap = max(peakRelativeGap, relativeGap);
        float block = LuminalRayGeometry(relativeGap, LuminalRayAO_RelativeBias,
            LuminalRayAO_RelativeShoulder, distancePixels, reach);
        // The captured visible color at an admitted interval or blocker is a luminal proxy.
        float interval = LuminalRayInterval(sceneDepth, lower, upper);
        float confidence = CAMERA_OBSCURA_HitConfidence(sceneDepth - rayDepth,
            max(LuminalRayAO_FrontBias, 0.0), max(LuminalRayAO_BackThickness, 0.0));
        float intervalWeight = interval * confidence * saturate(1.0 - distancePixels / reach);
        float weight = max(intervalWeight, block) * (1.0 - obstruction);
        if (weight > 0.0)
        {
            float light = CAMERA_OBSCURA_Luma(tex2Dlod(CAMERA_OBSCURA_FrameColorSampler, float4(sampleUv, 0.0, 0.0)).rgb);
            weightedLight += light * weight;
            observedWeight += weight;
        }
        // A nearer blocker suppresses later observations, but never its own observation.
        obstruction = max(obstruction, block);
    }
    // The measured ray brightness itself specifies the complementary shadow fraction.
    // The geometry and coverage remain evidence, not external intensity multipliers.
    float observedLight = LuminalRayLight(weightedLight, observedWeight);
    float validCoverage = saturate(coverage / 16.0);
    float shade = LuminalRayShadowFade(observedLight);
    // The ungated diagnostic displays the measured gap before the user threshold.
    if (LuminalRayAO_View == 13) return float4(shade, saturate(peakRelativeGap * 100.0), observedLight, validCoverage);
    return float4(shade, obstruction, observedLight, validCoverage);
}
void LuminalRayAO_TracePS(float4 position : SV_Position, float2 uv : TEXCOORD,
    out float4 evidenceOut : SV_Target0, out float4 directionOut : SV_Target1)
{
    // Unavailable brightness uses an exact negative sentinel, not black light.
    evidenceOut = float4(0.0, 0.0, -1.0, 0.0);
    directionOut = float4(0.0, 0.0, 0.0, 0.0);
    if (LuminalRayAO_View == 1 || LuminalRayAO_View == 11) return;
    // Final-image bypass does not run the march when disabled or at zero overall strength.
    if (LuminalRayAO_View == 0 && (!LuminalRayAO_Enabled || LuminalRayAO_OverallStrength <= 0.0)) return;
    float receiverDepth = CAMERA_OBSCURA_LoadDepth(uv);
    if (CAMERA_OBSCURA_DepthConfidence(receiverDepth) < 0.5) return;
    directionOut.z = 1.0;
    if (LuminalRayAO_View == 9 || LuminalRayAO_View == 14 || LuminalRayAO_View == 17) return;
    // Disabled or zero-strength clay shows its highlight endpoint without marching.
    if (LuminalRayAO_View == 16 && (!LuminalRayAO_Enabled || LuminalRayAO_OverallStrength <= 0.0)) return;
    float centerLight = CAMERA_OBSCURA_Luma(tex2Dlod(CAMERA_OBSCURA_FrameColorSampler, float4(uv, 0.0, 0.0)).rgb);
    float radius = clamp(LuminalRayAO_CueRadius, 2.0, min(12.0, clamp(LuminalRayAO_Reach, 4.0, 32.0)));
    float2 delta = CAMERA_OBSCURA_PixelSize() * radius;
    // Four local unintegrated derivative taps seed one ray, not four ray traversals.
    float3 east = LuminalRayAO_Probe(uv + float2(delta.x, 0.0), receiverDepth, centerLight);
    float3 west = LuminalRayAO_Probe(uv - float2(delta.x, 0.0), receiverDepth, centerLight);
    float3 south = LuminalRayAO_Probe(uv + float2(0.0, delta.y), receiverDepth, centerLight);
    float3 north = LuminalRayAO_Probe(uv - float2(0.0, delta.y), receiverDepth, centerLight);
    // Only the angular diagnostic modes use these central differences; ordinary shading is untouched.
    if (LuminalRayAO_View >= 20 && LuminalRayAO_View <= 23)
    {
        // Full paired coverage is required to define a two-dimensional heading.
        float completeCross = east.z * west.z * south.z * north.z;
        if (LuminalRayAO_View == 20 || LuminalRayAO_View == 22)
        {
            // Nearer depth is positive. Normalize by receiver depth, not source luminance.
            float2 depthDifference = float2(west.x - east.x, north.x - south.x) / max(receiverDepth, 0.000001);
            evidenceOut = LuminalRayAngularCue(depthDifference, radius, completeCross, 0.000001);
        }
        else
        {
            // Increasing captured luminance is positive. No geometry or shadow term enters its angle.
            float2 lightDifference = float2(east.y - west.y, south.y - north.y);
            evidenceOut = LuminalRayAngularCue(lightDifference, radius, completeCross, 0.00001);
        }
        // This observation is a local derivative, not another ray traversal.
        return;
    }
    // The experimental neighborhood derivative is diagnostic only.
    // Four extra local corner samples are point observations, not marched rays or transport.
    if (LuminalRayAO_View >= 24 && LuminalRayAO_View <= 27)
    {
        float3 northeast = LuminalRayAO_Probe(uv + float2(delta.x, -delta.y), receiverDepth, centerLight);
        float3 northwest = LuminalRayAO_Probe(uv + float2(-delta.x, -delta.y), receiverDepth, centerLight);
        float3 southeast = LuminalRayAO_Probe(uv + float2(delta.x, delta.y), receiverDepth, centerLight);
        float3 southwest = LuminalRayAO_Probe(uv + float2(-delta.x, delta.y), receiverDepth, centerLight);
        // Missing corners are not substituted with center values to invent a direction.
        float completeNeighborhood = east.z * west.z * south.z * north.z *
            northeast.z * northwest.z * southeast.z * southwest.z;
        if (LuminalRayAO_View == 24 || LuminalRayAO_View == 26)
        {
            // Positive points toward nearer depth; no luminance term is used.
            float depthScale = max(receiverDepth, 0.000001);
            float2 cardinalDifference = float2(west.x - east.x, north.x - south.x) / depthScale;
            float2 cornerDifference = float2(northwest.x + southwest.x - northeast.x - southeast.x,
                northwest.x + northeast.x - southwest.x - southeast.x) / depthScale;
            evidenceOut = LuminalRayStencilCue(cardinalDifference, cornerDifference, radius, completeNeighborhood, 0.000001);
        }
        else
        {
            // Positive points toward increasing apparent luminance, independently of depth slope.
            float2 cardinalDifference = float2(east.y - west.y, south.y - north.y);
            float2 cornerDifference = float2(northeast.y + southeast.y - northwest.y - southwest.y,
                southeast.y + southwest.y - northeast.y - northwest.y);
            evidenceOut = LuminalRayStencilCue(cardinalDifference, cornerDifference, radius, completeNeighborhood, 0.00001);
        }
        // Keep the original primary ray and composite untouched: no march in this mode.
        return;
    }
    // Preserve the raw relative foreground cue independently of its admission.
    float4 rawCue = float4(
        LuminalRayRelativeGap(receiverDepth, east.x, receiverDepth) * east.z,
        LuminalRayRelativeGap(receiverDepth, west.x, receiverDepth) * west.z,
        LuminalRayRelativeGap(receiverDepth, south.x, receiverDepth) * south.z,
        LuminalRayRelativeGap(receiverDepth, north.x, receiverDepth) * north.z);
    float cuePeak = max(max(rawCue.x, rawCue.y), max(rawCue.z, rawCue.w));
    // Use a threshold for cue admission, but choose the largest raw gap
    // without saturating away directional distinctions at strong edges.
    float4 foreground = max(rawCue - LuminalRayAO_RelativeBias, 0.0);
    if (LuminalRayAO_View == 12)
    {
        evidenceOut.y = saturate(cuePeak * 100.0);
        return;
    }
    if (LuminalRayAO_View == 15)
    {
        evidenceOut.y = saturate((cuePeak - LuminalRayAO_RelativeBias) / max(LuminalRayAO_RelativeShoulder, 0.000001));
        return;
    }
    float2 gradient = float2(east.y - west.y, south.y - north.y);
    float2 direction = LuminalRayAO_Direction(foreground, gradient);
    if (length(direction) <= 0.000001) return;
    directionOut.xy = direction;
    directionOut.w = 1.0;
    if (LuminalRayAO_View == 10 || LuminalRayAO_View == 19) return;
    // One call, one direction, one primary march, no recursive or cached lighting.
    float derivative = LuminalRayAO_LocalTangent(uv, direction, receiverDepth);
    evidenceOut = LuminalRayAO_March(uv, direction, receiverDepth, derivative, radius);
}
float3 LuminalRayAO_DirectionColor(float2 direction, float signal)
{
    // Direction is the outward screen-space ray; intensity encodes evidence.
    if (signal <= 0.000001) return float3(0.0, 0.0, 0.0);
    return float3(0.5 + direction * 0.5, 1.0) * saturate(signal);
}
float3 LuminalRayAO_ClayPosition(float2 uv, float depth, float halfFieldTangent)
{
    // Screen-to-view approximation: normalized linear depth is treated as view Z.
    float2 pixel = CAMERA_OBSCURA_PixelSize();
    float aspect = pixel.y / max(pixel.x, 0.000001);
    // Y is flipped to make the reconstructed normal's upward axis meaningful.
    return float3((uv.x * 2.0 - 1.0) * aspect * halfFieldTangent * depth,
        (1.0 - uv.y * 2.0) * halfFieldTangent * depth, depth);
}
float3 LuminalRayAO_ClayTangent(float2 uv, float2 offset, float centerDepth, float halfFieldTangent)
{
    // One-sided derivatives avoid carrying a foreground silhouette across a background.
    float2 negativeUv = uv - offset;
    float2 positiveUv = uv + offset;
    float negativeDepth = LuminalRayAO_Inside(negativeUv) ? CAMERA_OBSCURA_LoadDepth(negativeUv) : 0.0;
    float positiveDepth = LuminalRayAO_Inside(positiveUv) ? CAMERA_OBSCURA_LoadDepth(positiveUv) : 0.0;
    float negativeGap = abs(negativeDepth - centerDepth);
    float positiveGap = abs(positiveDepth - centerDepth);
    // Very large local relative depth jumps are not part of a reliable local normal.
    float tolerance = max(centerDepth * 0.05, 0.00000001);
    bool negativeValid = CAMERA_OBSCURA_DepthConfidence(negativeDepth) > 0.5 && negativeGap <= tolerance;
    bool positiveValid = CAMERA_OBSCURA_DepthConfidence(positiveDepth) > 0.5 && positiveGap <= tolerance;
    float3 center = LuminalRayAO_ClayPosition(uv, centerDepth, halfFieldTangent);
    // Prefer the most compatible side. If both fail, use a locally flat tangent.
    if (negativeValid && (!positiveValid || negativeGap < positiveGap))
        return center - LuminalRayAO_ClayPosition(negativeUv, negativeDepth, halfFieldTangent);
    if (positiveValid)
        return LuminalRayAO_ClayPosition(positiveUv, positiveDepth, halfFieldTangent) - center;
    return LuminalRayAO_ClayPosition(uv + offset, centerDepth, halfFieldTangent) - center;
}
float3 LuminalRayAO_ClayNormal(float2 uv, float depth)
{
    // This is form reconstruction only; it runs in the composite, not in another march.
    float halfFieldTangent = tan(clamp(LuminalRayAO_ClayFov, 30.0, 120.0) * 0.00872664626);
    float2 pixel = CAMERA_OBSCURA_PixelSize();
    float3 horizontal = LuminalRayAO_ClayTangent(uv, float2(pixel.x, 0.0), depth, halfFieldTangent);
    float3 vertical = LuminalRayAO_ClayTangent(uv, float2(0.0, pixel.y), depth, halfFieldTangent);
    // Normalize the tangents before crossing to avoid tiny near-depth cross products.
    if (length(horizontal) <= 0.000000000001 || length(vertical) <= 0.000000000001)
        return float3(0.0, 0.0, -1.0);
    float3 normal = cross(normalize(horizontal), normalize(vertical));
    if (length(normal) <= 0.000001) return float3(0.0, 0.0, -1.0);
    return normalize(normal);
}
float4 LuminalRayAO_Clay(float depth, float valid, float shadowFade, float alpha)
{
    // Unknown depth is background, not an invented surface.
    if (valid < 0.5 || CAMERA_OBSCURA_DepthConfidence(depth) < 0.5)
        return float4(saturate(LuminalRayAO_ClayBackground), alpha);
    // The ray-driven percentage, after the overall mix, blends the chosen clay endpoints.
    float shadow = saturate(shadowFade);
    float highlight = 1.0 - shadow;
    float3 material = saturate(LuminalRayAO_ClayTone) * highlight + saturate(LuminalRayAO_ClayShadow) * shadow;
    return float4(material, alpha);
}
float4 LuminalRayAO_ClayFormStudy(float2 uv, float depth, float valid, float alpha)
{
    // Retain the depth-form view as a separate diagnostic, not part of clay ray shading.
    if (valid < 0.5 || CAMERA_OBSCURA_DepthConfidence(depth) < 0.5)
        return float4(saturate(LuminalRayAO_ClayBackground), alpha);
    float3 normal = LuminalRayAO_ClayNormal(uv, depth);
    float3 studioKey = normalize(float3(-0.48, 0.58, -0.82));
    float form = LuminalClayForm(dot(normal, studioKey));
    return float4(saturate(LuminalRayAO_ClayTone) * form, alpha);
}
float4 LuminalRayAO_DisplayPS(float4 position : SV_Position, float2 uv : TEXCOORD) : SV_Target
{
    // The forced-output diagnostic establishes whether the technique actually runs.
    if (LuminalRayAO_View == 11) return float4(1.0, 0.0, 1.0, 1.0);
    float4 source = tex2Dlod(CAMERA_OBSCURA_FrameColorSampler, float4(uv, 0.0, 0.0));
    if (LuminalRayAO_View == 1) return source;
    if (LuminalRayAO_View == 0 && (!LuminalRayAO_Enabled || LuminalRayAO_OverallStrength <= 0.0)) return source;
    float4 direction = tex2Dlod(LuminalRayAO_DirectionSampler, float4(uv, 0.0, 0.0));
    if (LuminalRayAO_View == 9) return float4(direction.zzz, 1.0);
    if (LuminalRayAO_View == 10) return float4(direction.www, 1.0);
    if (LuminalRayAO_View == 14)
    {
        float depth = CAMERA_OBSCURA_LoadDepth(uv);
        float displayDepth = direction.z > 0.5 ? saturate(log2(1.0 + depth * 1000000.0) / 20.0) : 0.0;
        return float4(displayDepth.xxx, 1.0);
    }
    float4 evidence = tex2Dlod(LuminalRayAO_EvidenceSampler, float4(uv, 0.0, 0.0));
    // Encode only heading and admission: red/green are signed XY mapped to 0..1; blue is validity.
    if (LuminalRayAO_View == 19) return float4(LuminalRayAO_DirectionColor(direction.xy, direction.w), 1.0);
    if (LuminalRayAO_View == 20 || LuminalRayAO_View == 21 || LuminalRayAO_View == 24 || LuminalRayAO_View == 25)
        return float4(LuminalRayAO_DirectionColor(evidence.xy, evidence.w), 1.0);
    if (LuminalRayAO_View == 22 || LuminalRayAO_View == 23 || LuminalRayAO_View == 26 || LuminalRayAO_View == 27)
    {
        // This is a visualization gain only. The stored gradient magnitude is unchanged.
        float magnitude = direction.z > 0.5 ? saturate(evidence.z * 100.0) : 0.0;
        return float4(magnitude.xxx, 1.0);
    }
    float centerDepth = CAMERA_OBSCURA_LoadDepth(uv);
    // Use the stored brightness directly so that highlight and shadow remain complementary
    // even after the RGBA16F working field rounds the mean brightness.
    float rawShadow = LuminalRayShadowFade(evidence.z);
    // Apply a single global mix after the ray's fade has been determined.
    float darkening = LuminalRayAO_Enabled && direction.z > 0.5 ? rawShadow * saturate(LuminalRayAO_OverallStrength) : 0.0;
    if (LuminalRayAO_View == 16) return LuminalRayAO_Clay(centerDepth, direction.z, darkening, source.a);
    if (LuminalRayAO_View == 17) return LuminalRayAO_ClayFormStudy(uv, centerDepth, direction.z, source.a);
    if (LuminalRayAO_View == 18)
    {
        float observed = step(0.0, evidence.z) * step(0.5, direction.z);
        return float4(observed.xxx, 1.0);
    }
    if (LuminalRayAO_View == 2) return float4(darkening.xxx, 1.0);
    if (LuminalRayAO_View == 3) return float4(rawShadow.xxx, 1.0);
    if (LuminalRayAO_View == 4 || LuminalRayAO_View == 12 || LuminalRayAO_View == 13 || LuminalRayAO_View == 15) return float4(evidence.yyy, 1.0);
    if (LuminalRayAO_View == 5)
    {
        float brightness = saturate(evidence.z);
        return float4(brightness.xxx, 1.0);
    }
    if (LuminalRayAO_View == 6) return float4(LuminalRayAO_DirectionColor(direction.xy, evidence.z), 1.0);
    if (LuminalRayAO_View == 7) return float4(LuminalRayAO_DirectionColor(direction.xy, rawShadow), 1.0);
    if (LuminalRayAO_View == 8) return float4(evidence.www, 1.0);
    // Source highlight-to-black interpolation with a single final global mix.
    if (darkening <= 0.0) return source;
    return float4(source.rgb * (1.0 - darkening), source.a);
}
technique LUNAR_FLOWER_LuminalRayAO < ui_label = "Lunar Flower - Luminal Ray AO"; >
{
    pass CaptureFrameInputs
    {
        VertexShader = PostProcessVS;
        PixelShader = FrameInputCapturePS;
        RenderTarget0 = LFInput_LuminalRayAOColorTex;
        RenderTarget1 = LFInput_LuminalRayAODepthTex;
        ClearRenderTargets = true;
        VertexCount = 3;
    }
    pass SinglePrimaryMarch
    {
        VertexShader = PostProcessVS;
        PixelShader = LuminalRayAO_TracePS;
        RenderTarget0 = LuminalRayAO_EvidenceTexture;
        RenderTarget1 = LuminalRayAO_DirectionTexture;
    }
    pass Composite
    {
        VertexShader = PostProcessVS;
        PixelShader = LuminalRayAO_DisplayPS;
    }
}
