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
// RGBA: signed ray direction XY, valid depth, active ray (or candidate brightness in opted-in composite/pair modes).
texture2D LuminalRayAO_DirectionTexture { Width = BUFFER_WIDTH; Height = BUFFER_HEIGHT; Format = RGBA16F; MipLevels = 1; };
sampler2D LuminalRayAO_DirectionSampler { Texture = LuminalRayAO_DirectionTexture; MinFilter = POINT; MagFilter = POINT; MipFilter = POINT; AddressU = CLAMP; AddressV = CLAMP; };
// One shared current-frame tonal reference: low, mean, high, valid.
texture2D LuminalRayAO_SceneTexture { Width = 1; Height = 1; Format = RGBA32F; MipLevels = 1; };
sampler2D LuminalRayAO_SceneSampler { Texture = LuminalRayAO_SceneTexture; MinFilter = POINT; MagFilter = POINT; MipFilter = POINT; AddressU = CLAMP; AddressV = CLAMP; };
// All controls have an actual consumer; no secondary transport controls.
uniform bool LuminalRayAO_Enabled < ui_label = "Enable Luminal Ray AO"; > = true;
// Composite-only mix: the ray's own illumination and shadow evidence are unchanged.
uniform float LuminalRayAO_OverallStrength < ui_type = "slider"; ui_label = "Overall Strength"; ui_min = 0.0; ui_max = 1.0; ui_step = 0.01; ui_tooltip = "Blends the unshaded image with the complete ray-driven effect."; > = 0.30;
// Display-only exposure; gain 1 reproduces the raw normalized weight view.
uniform float LuminalRayAO_WeightViewGain < ui_type = "slider"; ui_category = "Diagnostic Visibility"; ui_label = "Ray Weight View Gain"; ui_min = 1.0; ui_max = 512.0; ui_step = 1.0; ui_tooltip = "Brightens only Ray Admitted Weight (view 30), retaining its full range. 1 shows raw normalized weight."; > = 128.0;
// Optional scene-relative receiver protection for games that already apply shading.
uniform bool LuminalRayAO_SceneAware < ui_label = "Scene Aware (Protect Existing Tonal Ends)"; ui_tooltip = "Protects relative shadows and highlights from extra AO, favoring scene midtones. Does not alter ray evidence."; > = false;
uniform int LuminalRayAO_View < ui_type = "combo"; ui_label = "Output"; ui_items = "Final Image\0Source\0Shadow Fade (Applied %)\0Ray Shadow (Raw %)\0Geometric Obstruction\0Ray Brightness (Highlight %)\0Luminal Direction\0Shade Direction\0March Coverage\0Depth Validity\0Active Ray\0Technique Test (Magenta)\0Depth Cue Gap (100x)\0March Gap (100x)\0Depth Value Log\0Cue Admission\0Clay Maquette (Ray Fade)\0Clay Form Study (Diagnostic)\0Ray Observation Valid\0March Heading (Unweighted)\0Depth Gradient Heading\0Luminance Gradient Heading\0Depth Gradient Magnitude (100x)\0Luminance Gradient Magnitude (100x)\0Depth Neighborhood Heading\0Luminance Neighborhood Heading\0Depth Neighborhood Magnitude (100x)\0Luminance Neighborhood Magnitude (100x)\0Ray Mean Observation Distance\0Ray Observation Distance Spread\0Ray Admitted Weight\0Blocker Sample Brightness\0Nonblocker Sample Brightness\0Blocker Sample Weight Share\0Ray Receiver Contrast\0Local Affine Contrast Prediction\0Ray Minus Local Prediction\0Scene Relative Luminance\0Scene Tonal Guidance\0Scene Reference (RGB Low Mean High)\0Concordance Near Brightness\0Concordance Far Brightness\0Concordance Near Weight Share\0Concordance Observed Transition\0Concordance Local Predicted Transition\0Concordance Trend Agreement\0Depth / Luminance Angular Agreement\0Concordance Candidate Brightness\0Concordance Image Delta (32x)\0Concordance Status\0Concordance A/B (Primary Left)\0Concordance Blend Weight\0Concordance Reconstructed Endpoint\0Concordance Observed Brightness Range\0Concordance Endpoint Minus Primary (8x)\0Concordance Applied Fade Delta (32x)\0Concordance Application Clipping\0Feather Image Delta (32x)\0Feather Neighbor Support\0Feather A/B (Unfeathered Left)\0"; > = 0;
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
// Provisional guided detail reclamation, off by default; existing raw ray evidence is immutable.
uniform bool LuminalRayAO_ConcordanceEnabled < ui_label = "Enable One-Ray Concordance"; ui_category = "One-Ray Concordance"; ui_tooltip = "Reconstructs the nearest observed ray endpoint only when measured and local trends agree. No new samples."; > = false;
uniform float LuminalRayAO_ConcordanceShare < ui_type = "slider"; ui_category = "One-Ray Concordance"; ui_label = "Concordance Maximum Share"; ui_min = 0.0; ui_max = 1.0; ui_step = 0.01; > = 0.75;
// Independent application gain on the signed admitted correction, not on measured luminance.
uniform float LuminalRayAO_ConcordanceApplicationGain < ui_type = "slider"; ui_category = "One-Ray Concordance"; ui_label = "Concordance Application Gain"; ui_min = 0.0; ui_max = 8.0; ui_step = 0.05; ui_tooltip = "0 = original primary fade, 1 = previous endpoint application, above 1 = bounded detail contrast. Overall Strength and scene protection still apply."; > = 4.0;
// Feather only admitted signed detail; primary shading and ray samples are never filtered.
uniform float LuminalRayAO_FeatherStrength < ui_type = "slider"; ui_category = "Concordance Feathering"; ui_label = "Feather Strength"; ui_min = 0.0; ui_max = 1.0; ui_step = 0.01; ui_tooltip = "0 restores the unfeathered application; 1 fully blends compatible nearby corrections."; > = 0.75;
uniform float LuminalRayAO_FeatherRadius < ui_type = "slider"; ui_category = "Concordance Feathering"; ui_label = "Feather Radius (px)"; ui_min = 1.0; ui_max = 4.0; ui_step = 1.0; > = 2.0;
uniform float LuminalRayAO_FeatherDepthTolerance < ui_type = "drag"; ui_category = "Concordance Feathering"; ui_label = "Feather Relative Depth Tolerance"; ui_min = 0.0001; ui_max = 0.02; ui_step = 0.0001; > = 0.004;
bool LuminalRayAO_ConcordanceApply()
{
    return LuminalRayAO_ConcordanceEnabled && LuminalRayAO_Enabled && LuminalRayAO_OverallStrength > 0.0 &&
        LuminalRayAO_ConcordanceShare > 0.0 && LuminalRayAO_ConcordanceApplicationGain > 0.0 &&
        (LuminalRayAO_View == 0 || LuminalRayAO_View == 2 || LuminalRayAO_View == 16);
}
bool LuminalRayAO_ConcordanceInspect()
{
    return LuminalRayAO_View >= 40 && LuminalRayAO_View <= 59;
}
float4 LuminalRayAO_SceneReferencePS(float4 position : SV_Position, float2 uv : TEXCOORD) : SV_Target
{
    // The shared 1x1 target is written even when not needed, so stale reference data cannot leak.
    bool inspect = LuminalRayAO_View >= 37 && LuminalRayAO_View <= 39;
    bool apply = LuminalRayAO_SceneAware && LuminalRayAO_Enabled && LuminalRayAO_OverallStrength > 0.0 &&
        (LuminalRayAO_View == 0 || LuminalRayAO_View == 2 || LuminalRayAO_View == 16 || LuminalRayAO_View == 48 || LuminalRayAO_View == 50 || LuminalRayAO_View == 55 || LuminalRayAO_View == 57 || LuminalRayAO_View == 59);
    if (!inspect && !apply) return float4(0.0, 0.0, 0.0, 0.0);
    // A deterministic 32x32 stratified grid across the captured frame, not more rays.
    float lowest = 1.0;
    float highest = 0.0;
    float mean = 0.0;
    float moment = 0.0;
    float count = 0.0;
    [loop]
    for (int sceneSample = 0; sceneSample < 1024; ++sceneSample)
    {
        float2 sampleUv = (float2((float)(sceneSample % 32), (float)(sceneSample / 32)) + float2(0.5, 0.5)) / 32.0;
        float light = CAMERA_OBSCURA_Luma(tex2Dlod(CAMERA_OBSCURA_FrameColorSampler, float4(sampleUv, 0.0, 0.0)).rgb);
        // Reject nonfinite or otherwise unusable computed luminance.
        if (!(light >= 0.0 && light <= 1.0)) continue;
        lowest = min(lowest, light);
        highest = max(highest, light);
        count += 1.0;
        float deviation = light - mean;
        mean += deviation / count;
        moment += deviation * (light - mean);
    }
    // Do not extrapolate a reference from sparse valid samples.
    if (count < 512.0) return float4(0.0, 0.0, 0.0, 0.0);
    // Limit the influence of isolated black/white outliers. These are moment-based
    // tonal anchors, not percentiles or exact extrema of the original full image.
    float spread = sqrt(max(moment / count, 0.0));
    float lower = max(lowest, mean - 2.0 * spread);
    float upper = min(highest, mean + 2.0 * spread);
    return float4(lower, mean, upper, 1.0);
}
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
// The optional records describe the original admitted samples; they do not choose or attenuate them.
float4 LuminalRayAO_March(float2 uv, float2 direction, float receiverDepth, float tangentDerivative, float anchorDistance,
    out float4 momentsOut, out float4 partitionOut, out float4 nearOut, out float4 farOut, out float4 endpointOut)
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
    // Instrument only these diagnostic modes. No extra ray, sample, or color read.
    bool collectConcordance = LuminalRayAO_View >= 28 && LuminalRayAO_View <= 36;
    float meanDistance = 0.0;
    float weightedDistanceM2 = 0.0;
    float blockerWeightedLight = 0.0;
    float blockerWeight = 0.0;
    float nonblockerWeightedLight = 0.0;
    float nonblockerWeight = 0.0;
    // Stable weighted moments reconstruct two complementary distance-conditioned profiles.
    // The observed support is discovered in this one traversal, not imposed by the cue radius.
    bool collectTransition = LuminalRayAO_ConcordanceApply() || LuminalRayAO_ConcordanceInspect();
    float transitionWeight = 0.0;
    float transitionDistance = 0.0;
    float transitionLight = 0.0;
    float transitionDistanceM2 = 0.0;
    float transitionCovariance = 0.0;
    float firstDistance = reach;
    float lastDistance = 0.0;
    float minimumLight = 1.0;
    float maximumLight = 0.0;
    // Endpoint, measured minimum, measured maximum, valid fit.
    endpointOut = float4(-1.0, 1.0, 0.0, 0.0);
    nearOut = float4(-1.0, 0.0, 0.0, 0.0);
    farOut = float4(-1.0, 0.0, 0.0, 0.0);
    momentsOut = float4(0.0, 0.0, 0.0, 0.0);
    partitionOut = float4(-1.0, -1.0, 0.0, 0.0);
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
            if (collectTransition && light >= 0.0 && light <= 1.0)
            {
                // Online weighted covariance avoids a second traversal or stored sample array.
                transitionWeight += weight;
                float fraction = weight / transitionWeight;
                float distanceDelta = distancePixels - transitionDistance;
                float lightDelta = light - transitionLight;
                transitionDistance += fraction * distanceDelta;
                transitionLight += fraction * lightDelta;
                transitionDistanceM2 += weight * distanceDelta * (distancePixels - transitionDistance);
                transitionCovariance += weight * distanceDelta * (light - transitionLight);
                firstDistance = min(firstDistance, distancePixels);
                lastDistance = max(lastDistance, distancePixels);
                minimumLight = min(minimumLight, light);
                maximumLight = max(maximumLight, light);
            }
            if (collectConcordance)
            {
                // Use the actual admitted weight and distance; depth coverage is not observation mass.
                float fractionalDistance = distancePixels / reach;
                // Weighted online variance avoids cancellation when all samples lie at one distance.
                float distanceDelta = fractionalDistance - meanDistance;
                meanDistance += (weight / observedWeight) * distanceDelta;
                weightedDistanceM2 += weight * distanceDelta * (fractionalDistance - meanDistance);
                // Separate samples where the ray's geometry test reported positive obstruction.
                // This is a partition of observations, not a physical light transport decomposition.
                if (block > 0.0)
                {
                    blockerWeightedLight += light * weight;
                    blockerWeight += weight;
                }
                else
                {
                    nonblockerWeightedLight += light * weight;
                    nonblockerWeight += weight;
                }
            }
        }
        // A nearer blocker suppresses later observations, but never its own observation.
        obstruction = max(obstruction, block);
    }
    // The measured ray brightness itself specifies the complementary shadow fraction.
    // The geometry and coverage remain evidence, not external intensity multipliers.
    float observedLight = LuminalRayLight(weightedLight, observedWeight);
    if (collectConcordance && observedWeight > 0.000001)
    {
        float distanceVariance = max(weightedDistanceM2 / observedWeight, 0.0);
        momentsOut = float4(meanDistance, sqrt(distanceVariance), observedWeight / 16.0, 1.0);
        partitionOut = float4(LuminalRayLight(blockerWeightedLight, blockerWeight),
            LuminalRayLight(nonblockerWeightedLight, nonblockerWeight), blockerWeight / observedWeight, 1.0);
    }
    // For sample distance d, t = (d-first)/(last-first): near weight w*(1-t), far weight w*t.
    // Their sums and means follow exactly from the first and centered second moments.
    if (collectTransition && transitionWeight > 0.000001)
    {
        float extent = lastDistance - firstDistance;
        endpointOut.y = minimumLight;
        endpointOut.z = maximumLight;
        if (extent <= 0.0001)
            nearOut = float4(transitionLight, transitionDistance, transitionWeight, 1.0); // one resolved position only
        else
        {
            float leftDistance = max(transitionDistance - firstDistance, 0.0);
            float rightDistance = max(lastDistance - transitionDistance, 0.0);
            float nearMass = transitionWeight * saturate(rightDistance / extent);
            float farMass = transitionWeight * saturate(leftDistance / extent);
            float variance = max(transitionDistanceM2 / transitionWeight, 0.0);
            float covariance = transitionCovariance / transitionWeight;
            // Fit the observed brightness trend at the actual nearest admitted distance.
            // This is interpolation over the observed distance domain, never a receiver extrapolation.
            if (variance > 0.00000001)
            {
                float fittedEndpoint = transitionLight - (covariance / variance) * leftDistance;
                // No reconstructed value can escape the actual admitted luminance range.
                endpointOut = float4(clamp(fittedEndpoint, minimumLight, maximumLight), minimumLight, maximumLight, 1.0);
            }
            if (nearMass > 0.000001 && rightDistance > 0.000001)
                nearOut = float4(saturate(transitionLight - covariance / rightDistance),
                    clamp(transitionDistance - variance / rightDistance, firstDistance, lastDistance), nearMass, 1.0);
            if (farMass > 0.000001 && leftDistance > 0.000001)
                farOut = float4(saturate(transitionLight + covariance / leftDistance),
                    clamp(transitionDistance + variance / leftDistance, firstDistance, lastDistance), farMass, 1.0);
        }
    }
    float validCoverage = saturate(coverage / 16.0);
    float shade = LuminalRayShadowFade(observedLight);
    // The ungated diagnostic displays the measured gap before the user threshold.
    if (LuminalRayAO_View == 13) return float4(shade, saturate(peakRelativeGap * 100.0), observedLight, validCoverage);
    return float4(shade, obstruction, observedLight, validCoverage);
}
// Result: candidate brightness, agreement, bounded interpolation weight, status.
float4 LuminalRayAO_Concordance(float primary, float4 nearRecord, float4 farRecord, float4 endpointRecord, float projectedDerivative, float completeCross, float maximumShare)
{
    float4 result = float4(primary, 0.0, 0.0, 0.0);
    if (!(primary >= 0.0 && primary <= 1.0)) return result;
    if (nearRecord.w < 0.5 && farRecord.w < 0.5) return result;
    if (nearRecord.w < 0.5) { result.w = 2.0; return result; }
    if (farRecord.w < 0.5) { result.w = 1.0; return result; }
    // No correction without two nonempty distance groups and a complete local cross.
    float separation = farRecord.y - nearRecord.y;
    if (!(completeCross > 0.5 && separation > 0.000001 && nearRecord.z > 0.000001 && farRecord.z > 0.000001 &&
        nearRecord.x >= 0.0 && nearRecord.x <= 1.0 && farRecord.x >= 0.0 && farRecord.x <= 1.0))
    { result.w = 3.0; return result; }
    float observedTransition = farRecord.x - nearRecord.x;
    float predictedTransition = projectedDerivative * separation;
    if (!(abs(observedTransition) > 0.00001 && abs(predictedTransition) > 0.00001))
    { result.w = 4.0; return result; }
    if (observedTransition * predictedTransition <= 0.0) { result.w = 5.0; return result; }
    // Signed trend agreement must include both direction and relative magnitude.
    float agreement = 2.0 * min(abs(observedTransition), abs(predictedTransition)) /
        (abs(observedTransition) + abs(predictedTransition));
    float nearShare = nearRecord.z / (nearRecord.z + farRecord.z);
    // Agreement and support authorize the reconstruction once; they do not repeatedly attenuate it.
    // The fixed provisional gates reject a >3:1 trend-magnitude mismatch or <5% profile mass.
    if (!(agreement >= 0.5 && nearShare >= 0.05 && nearShare <= 0.95))
        return float4(primary, saturate(agreement), 0.0, 7.0);
    if (!(endpointRecord.w > 0.5 && endpointRecord.y >= 0.0 && endpointRecord.z <= 1.0 &&
        endpointRecord.y <= endpointRecord.x && endpointRecord.x <= endpointRecord.z))
        return float4(primary, saturate(agreement), 0.0, 8.0);
    // Admitted endpoint must lie on the near side of the raw mean according to the observed trend.
    if ((endpointRecord.x - primary) * observedTransition > 0.00000001)
        return float4(primary, saturate(agreement), 0.0, 8.0);
    float blend = saturate(maximumShare);
    result = float4(saturate(primary + blend * (endpointRecord.x - primary)), saturate(agreement), blend, 6.0);
    return result;
}
void LuminalRayAO_TracePS(float4 position : SV_Position, float2 uv : TEXCOORD,
    out float4 evidenceOut : SV_Target0, out float4 directionOut : SV_Target1)
{
    // Unavailable brightness uses an exact negative sentinel, not black light.
    evidenceOut = float4(0.0, 0.0, -1.0, 0.0);
    directionOut = float4(0.0, 0.0, 0.0, 0.0);
    // Scene inspection needs only the shared color reference, not depth or ray traversal.
    if (LuminalRayAO_View >= 37 && LuminalRayAO_View <= 39) return;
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
    float4 moments = float4(0.0, 0.0, 0.0, 0.0);
    float4 partition = float4(-1.0, -1.0, 0.0, 0.0);
    float4 nearRecord = float4(-1.0, 0.0, 0.0, 0.0);
    float4 farRecord = float4(-1.0, 0.0, 0.0, 0.0);
    float4 endpointRecord = float4(-1.0, 1.0, 0.0, 0.0);
    evidenceOut = LuminalRayAO_March(uv, direction, receiverDepth, derivative, radius, moments, partition, nearRecord, farRecord, endpointRecord);
    if (LuminalRayAO_ConcordanceApply() || LuminalRayAO_ConcordanceInspect())
    {
        float primary = evidenceOut.z;
        float complete = east.z * west.z * south.z * north.z;
        float projected = dot(gradient, direction) / max(2.0 * radius, 0.000001);
        float4 result = LuminalRayAO_Concordance(primary, nearRecord, farRecord, endpointRecord, projected, complete, LuminalRayAO_ConcordanceShare);
        // Preserve primary evidence, repurpose active-ray channel only for composite consumers.
        if (LuminalRayAO_ConcordanceApply() || LuminalRayAO_View == 48 || LuminalRayAO_View == 50 || LuminalRayAO_View == 55 || LuminalRayAO_View == 56 || LuminalRayAO_View == 57 || LuminalRayAO_View == 58 || LuminalRayAO_View == 59)
            directionOut.w = result.x;
        else if (LuminalRayAO_ConcordanceInspect())
        {
            evidenceOut = float4(0.0, 0.0, 0.0, 0.0);
            bool both = nearRecord.w > 0.5 && farRecord.w > 0.5;
            if (LuminalRayAO_View == 40 && nearRecord.w > 0.5) evidenceOut = float4(nearRecord.x, 0.0, 0.0, 1.0);
            if (LuminalRayAO_View == 41 && farRecord.w > 0.5) evidenceOut = float4(farRecord.x, 0.0, 0.0, 1.0);
            if (LuminalRayAO_View == 42 && (nearRecord.w > 0.5 || farRecord.w > 0.5))
                evidenceOut = float4(nearRecord.z / max(nearRecord.z + farRecord.z, 0.000001), 0.0, 0.0, 1.0);
            if (LuminalRayAO_View == 43 && both) evidenceOut = float4(farRecord.x - nearRecord.x, 0.0, 0.0, 1.0);
            if (LuminalRayAO_View == 44 && both && complete > 0.5)
                evidenceOut = float4(projected * (farRecord.y - nearRecord.y), 0.0, 0.0, 1.0);
            if (LuminalRayAO_View == 45 && result.w >= 4.0) evidenceOut = float4(result.y, 0.0, 0.0, 1.0);
            if (LuminalRayAO_View == 46)
            {
                // Independently compare signed geometry/luminance headings; do not impose their agreement.
                float2 depthDifference = float2(west.x - east.x, north.x - south.x) / max(receiverDepth, 0.000001);
                float4 geometryCue = LuminalRayAngularCue(depthDifference, radius, complete, 0.000001);
                float4 lightCue = LuminalRayAngularCue(gradient, radius, complete, 0.00001);
                if (geometryCue.w > 0.5 && lightCue.w > 0.5)
                    evidenceOut = float4(clamp(dot(geometryCue.xy, lightCue.xy), -1.0, 1.0), 0.0, 0.0, 1.0);
            }
            if (LuminalRayAO_View == 47 && primary >= 0.0) evidenceOut = float4(result.x, 0.0, 0.0, 1.0);
            if (LuminalRayAO_View == 49) evidenceOut = float4(result.w, 0.0, 0.0, 1.0);
            if (LuminalRayAO_View == 51 && result.w >= 4.0) evidenceOut = float4(result.z, 0.0, 0.0, 1.0);
            if (LuminalRayAO_View == 52 && endpointRecord.w > 0.5)
                evidenceOut = float4(endpointRecord.x, 0.0, 0.0, 1.0);
            if (LuminalRayAO_View == 53 && (nearRecord.w > 0.5 || farRecord.w > 0.5))
                evidenceOut = float4(endpointRecord.z - endpointRecord.y, 0.0, 0.0, 1.0);
            if (LuminalRayAO_View == 54 && endpointRecord.w > 0.5 && primary >= 0.0)
                evidenceOut = float4(endpointRecord.x - primary, 0.0, 0.0, 1.0);
        }
    }
    if (LuminalRayAO_View >= 28 && LuminalRayAO_View <= 36)
    {
        // New diagnostic payload: X = raw metric, W = admitted metric validity.
        float observedBrightness = evidenceOut.z;
        evidenceOut = float4(0.0, 0.0, 0.0, 0.0);
        if (moments.w < 0.5) return;
        if (LuminalRayAO_View == 28) evidenceOut = float4(moments.x, 0.0, 0.0, 1.0);
        if (LuminalRayAO_View == 29) evidenceOut = float4(moments.y, 0.0, 0.0, 1.0);
        if (LuminalRayAO_View == 30) evidenceOut = float4(moments.z, 0.0, 0.0, 1.0);
        if (LuminalRayAO_View == 31 && partition.x >= 0.0) evidenceOut = float4(partition.x, 0.0, 0.0, 1.0);
        if (LuminalRayAO_View == 32 && partition.y >= 0.0) evidenceOut = float4(partition.y, 0.0, 0.0, 1.0);
        if (LuminalRayAO_View == 33) evidenceOut = float4(partition.z, 0.0, 0.0, 1.0);
        if (LuminalRayAO_View == 34) evidenceOut = float4(observedBrightness - centerLight, 0.0, 0.0, 1.0);
        if (LuminalRayAO_View == 35 || LuminalRayAO_View == 36)
        {
            // A local affine model is a comparison, not an illumination estimate or a shading authority.
            // Four corner reads augment the existing axial taps only for these diagnostics.
            float3 northeast = LuminalRayAO_Probe(uv + float2(delta.x, -delta.y), receiverDepth, centerLight);
            float3 northwest = LuminalRayAO_Probe(uv + float2(-delta.x, -delta.y), receiverDepth, centerLight);
            float3 southeast = LuminalRayAO_Probe(uv + float2(delta.x, delta.y), receiverDepth, centerLight);
            float3 southwest = LuminalRayAO_Probe(uv + float2(-delta.x, delta.y), receiverDepth, centerLight);
            float complete = east.z * west.z * south.z * north.z *
                northeast.z * northwest.z * southeast.z * southwest.z;
            if (complete < 0.5) return;
            float2 cardinal = float2(east.y - west.y, south.y - north.y);
            float2 corners = float2(northeast.y + southeast.y - northwest.y - southwest.y,
                southeast.y + southwest.y - northeast.y - northwest.y);
            // Zero derivative is a valid affine prediction with complete support, even without a heading.
            float4 localCue = LuminalRayStencilCue(cardinal, corners, radius, complete, 0.0);
            float projectedDerivative = dot(localCue.xy, direction) * localCue.z;
            float meanDistancePixels = moments.x * clamp(LuminalRayAO_Reach, 4.0, 32.0);
            float prediction = projectedDerivative * meanDistancePixels;
            float observedContrast = observedBrightness - centerLight;
            float metric = LuminalRayAO_View == 35 ? prediction : observedContrast - prediction;
            evidenceOut = float4(metric, 0.0, 0.0, 1.0);
        }
    }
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
// Complement of a cubic smoothstep: continuous rejection at the support boundary.
float LuminalRayAO_FeatherWeight(float difference, float tolerance)
{
    float fraction = saturate(difference / tolerance);
    return 1.0 - fraction * fraction * (3.0 - 2.0 * fraction);
}
// Return (weighted signed correction, accepted weight); neither a new ray nor an AO kernel.
float2 LuminalRayAO_FeatherTap(float2 tapUv, float receiverDepth, float primary, float2 heading, float centerDelta)
{
    if (!LuminalRayAO_Inside(tapUv)) return float2(0.0, 0.0);
    float tapDepth = CAMERA_OBSCURA_LoadDepth(tapUv);
    if (CAMERA_OBSCURA_DepthConfidence(tapDepth) < 0.5) return float2(0.0, 0.0);
    float depthGap = abs(tapDepth - receiverDepth) / max(max(tapDepth, receiverDepth), 0.000001);
    float depthWeight = LuminalRayAO_FeatherWeight(depthGap, clamp(LuminalRayAO_FeatherDepthTolerance, 0.0001, 0.02));
    if (depthWeight <= 0.0) return float2(0.0, 0.0);
    float4 tapEvidence = tex2Dlod(LuminalRayAO_EvidenceSampler, float4(tapUv, 0.0, 0.0));
    if (!(tapEvidence.z >= 0.0 && tapEvidence.z <= 1.0)) return float2(0.0, 0.0);
    float lightWeight = LuminalRayAO_FeatherWeight(abs(tapEvidence.z - primary), 0.15);
    if (lightWeight <= 0.0) return float2(0.0, 0.0);
    float4 tapDirection = tex2Dlod(LuminalRayAO_DirectionSampler, float4(tapUv, 0.0, 0.0));
    if (!(tapDirection.z > 0.5 && tapDirection.w >= 0.0 && tapDirection.w <= 1.0 && length(tapDirection.xy) > 0.5)) return float2(0.0, 0.0);
    float angularWeight = saturate(dot(heading, normalize(tapDirection.xy)));
    float weight = depthWeight * lightWeight * angularWeight;
    float tapDelta = LuminalRayShadowFade(tapDirection.w) - LuminalRayShadowFade(tapEvidence.z);
    // Opposed signed detail is neutral support; it cannot reverse the receiver's correction.
    if (tapDelta * centerDelta < 0.0) tapDelta = 0.0;
    return float2(weight * tapDelta, weight);
}
bool LuminalRayAO_FeatherActive(float rawShadow, float candidateShadow, float4 evidence, float4 direction)
{
    return LuminalRayAO_FeatherStrength > 0.0 && LuminalRayAO_ConcordanceApplicationGain > 0.0 &&
        LuminalRayAO_Enabled && LuminalRayAO_OverallStrength > 0.0 &&
        rawShadow != candidateShadow && evidence.z >= 0.0 && evidence.z <= 1.0 &&
        direction.z > 0.5 && length(direction.xy) > 0.5 && direction.w >= 0.0 && direction.w <= 1.0;
}
// Return feathered candidate fade and normalized neighbor support. Zero correction stays zero.
float2 LuminalRayAO_FeatherShadow(float2 uv, float rawShadow, float candidateShadow, float4 evidence, float4 direction, float receiverDepth)
{
    if (!LuminalRayAO_FeatherActive(rawShadow, candidateShadow, evidence, direction) ||
        CAMERA_OBSCURA_DepthConfidence(receiverDepth) < 0.5) return float2(candidateShadow, 0.0);
    float centerDelta = candidateShadow - rawShadow;
    float2 radius = CAMERA_OBSCURA_PixelSize() * floor(clamp(LuminalRayAO_FeatherRadius, 1.0, 4.0) + 0.5);
    float2 heading = normalize(direction.xy);
    float2 support = LuminalRayAO_FeatherTap(uv + float2(radius.x, 0.0), receiverDepth, evidence.z, heading, centerDelta);
    support = support + LuminalRayAO_FeatherTap(uv - float2(radius.x, 0.0), receiverDepth, evidence.z, heading, centerDelta);
    support = support + LuminalRayAO_FeatherTap(uv + float2(0.0, radius.y), receiverDepth, evidence.z, heading, centerDelta);
    support = support + LuminalRayAO_FeatherTap(uv - float2(0.0, radius.y), receiverDepth, evidence.z, heading, centerDelta);
    if (support.y <= 0.0) return float2(candidateShadow, 0.0);
    float averagedDelta = (centerDelta + support.x) / (1.0 + support.y);
    float filteredDelta = centerDelta + saturate(LuminalRayAO_FeatherStrength) * (averagedDelta - centerDelta);
    // Feather within admitted support, not beyond it: preserve sign and bound the fade.
    return float2(saturate(rawShadow + filteredDelta), saturate(support.y / 4.0));
}
// Evidence is untouched. Amplify only the signed difference between the admitted
// endpoint fade and the primary fade, bounded before the master strength and scene guide.
float LuminalRayAO_ApplicationShadow(float rawShadow, float candidateShadow, float gain)
{
    float boundedGain = clamp(gain, 0.0, 8.0);
    // Exact neutral and legacy identities avoid unnecessary arithmetic/rounding.
    if (boundedGain == 0.0 || rawShadow == candidateShadow) return rawShadow;
    if (boundedGain == 1.0) return candidateShadow;
    return saturate(rawShadow + boundedGain * (candidateShadow - rawShadow));
}
float LuminalRayAO_ApplyFade(float shadow, float4 source, float validDepth, bool useScene)
{
    float darkening = LuminalRayAO_Enabled && validDepth > 0.5 ? shadow * saturate(LuminalRayAO_OverallStrength) : 0.0;
    if (LuminalRayAO_SceneAware && darkening > 0.0 && useScene)
    {
        float4 reference = tex2Dlod(LuminalRayAO_SceneSampler, float4(0.5, 0.5, 0.0, 0.0));
        float rank = LuminalRayScenePosition(CAMERA_OBSCURA_Luma(source.rgb), reference);
        darkening *= LuminalRaySceneGuide(rank, reference);
    }
    return darkening;
}
float4 LuminalRayAO_ConcordancePair(float2 uv)
{
    // Both sides refer to the same captured frame and the same primary ray field.
    bool rightSide = uv.x >= 0.5;
    float2 sampleUv = uv;
    if (LuminalRayAO_View == 50 || LuminalRayAO_View == 59)
    {
        if (uv.y < 0.25 || uv.y >= 0.75) return float4(0.0, 0.0, 0.0, 1.0);
        sampleUv = float2((uv.x - (rightSide ? 0.5 : 0.0)) * 2.0, (uv.y - 0.25) * 2.0);
    }
    float4 source = tex2Dlod(CAMERA_OBSCURA_FrameColorSampler, float4(sampleUv, 0.0, 0.0));
    float4 evidence = tex2Dlod(LuminalRayAO_EvidenceSampler, float4(sampleUv, 0.0, 0.0));
    float4 direction = tex2Dlod(LuminalRayAO_DirectionSampler, float4(sampleUv, 0.0, 0.0));
    float primary = evidence.z;
    float candidate = primary >= 0.0 ? direction.w : primary;
    float rawShadow = LuminalRayShadowFade(primary);
    float candidateShadow = LuminalRayShadowFade(candidate);
    float receiverDepth = 0.0;
    if (LuminalRayAO_FeatherActive(rawShadow, candidateShadow, evidence, direction))
        receiverDepth = CAMERA_OBSCURA_LoadDepth(sampleUv);
    float2 feathered = LuminalRayAO_FeatherShadow(sampleUv, rawShadow, candidateShadow, evidence, direction, receiverDepth);
    if (LuminalRayAO_View == 58)
        return float4(feathered.y, feathered.y, feathered.y, 1.0);
    float selectedShadow = LuminalRayAO_ApplicationShadow(rawShadow, feathered.x, LuminalRayAO_ConcordanceApplicationGain);
    if (LuminalRayAO_View == 56)
    {
        // Pre-master clipping fraction, not rendered brightness. Black means no requested correction.
        float requested = clamp(LuminalRayAO_ConcordanceApplicationGain, 0.0, 8.0) * abs(feathered.x - rawShadow);
        if (!(direction.z > 0.5 && requested > 0.000001)) return float4(0.0, 0.0, 0.0, 1.0);
        float retained = saturate(abs(selectedShadow - rawShadow) / requested);
        return float4(1.0 - retained, retained, 1.0, 1.0);
    }
    float originalFade = LuminalRayAO_ApplyFade(rawShadow, source, direction.z, true);
    float candidateFade = LuminalRayAO_ApplyFade(selectedShadow, source, direction.z, true);
    if (LuminalRayAO_View == 55)
    {
        // Applied fade change after master strength and scene guide, before receiver brightness.
        float fadeDifference = originalFade - candidateFade;
        return float4(saturate(max(fadeDifference, 0.0) * 32.0), saturate(max(-fadeDifference, 0.0) * 32.0), 0.0, 1.0);
    }
    if (LuminalRayAO_View == 50)
        return float4(source.rgb * (1.0 - (rightSide ? candidateFade : originalFade)), source.a);
    if (LuminalRayAO_View == 57 || LuminalRayAO_View == 59)
    {
        float unfeatheredShadow = LuminalRayAO_ApplicationShadow(rawShadow, candidateShadow, LuminalRayAO_ConcordanceApplicationGain);
        float unfeatheredFade = LuminalRayAO_ApplyFade(unfeatheredShadow, source, direction.z, true);
        if (LuminalRayAO_View == 59)
            return float4(source.rgb * (1.0 - (rightSide ? candidateFade : unfeatheredFade)), source.a);
        float featherDifference = CAMERA_OBSCURA_Luma(source.rgb * (1.0 - candidateFade)) -
            CAMERA_OBSCURA_Luma(source.rgb * (1.0 - unfeatheredFade));
        return float4(saturate(max(featherDifference, 0.0) * 32.0), saturate(max(-featherDifference, 0.0) * 32.0), 0.0, 1.0);
    }
    // Display-only gain on actual rendered luminance, after the same master strength and scene guide.
    float difference = CAMERA_OBSCURA_Luma(source.rgb * (1.0 - candidateFade)) -
        CAMERA_OBSCURA_Luma(source.rgb * (1.0 - originalFade));
    return float4(saturate(max(difference, 0.0) * 32.0), saturate(max(-difference, 0.0) * 32.0), 0.0, 1.0);
}
float4 LuminalRayAO_DisplayPS(float4 position : SV_Position, float2 uv : TEXCOORD) : SV_Target
{
    if (LuminalRayAO_View == 48 || LuminalRayAO_View == 50 || LuminalRayAO_View == 55 || LuminalRayAO_View == 56 || LuminalRayAO_View == 57 || LuminalRayAO_View == 58 || LuminalRayAO_View == 59) return LuminalRayAO_ConcordancePair(uv);
    // The forced-output diagnostic establishes whether the technique actually runs.
    if (LuminalRayAO_View == 11) return float4(1.0, 0.0, 1.0, 1.0);
    float4 source = tex2Dlod(CAMERA_OBSCURA_FrameColorSampler, float4(uv, 0.0, 0.0));
    if (LuminalRayAO_View == 1) return source;
    if (LuminalRayAO_View >= 37 && LuminalRayAO_View <= 39)
    {
        float4 reference = tex2Dlod(LuminalRayAO_SceneSampler, float4(0.5, 0.5, 0.0, 0.0));
        if (reference.w < 0.5) return float4(0.0, 0.0, 0.0, 1.0);
        if (LuminalRayAO_View == 39) return float4(reference.rgb, 1.0);
        float rank = LuminalRayScenePosition(CAMERA_OBSCURA_Luma(source.rgb), reference);
        if (rank < 0.0) return float4(0.0, 0.0, 0.0, 1.0);
        float metric = LuminalRayAO_View == 37 ? rank : LuminalRaySceneGuide(rank, reference);
        // Blue marks a resolved relative coordinate, including valid zero protection.
        return float4(metric, metric, 1.0, 1.0);
    }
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
    if (LuminalRayAO_ConcordanceInspect())
    {
        if (evidence.w < 0.5) return float4(0.0, 0.0, 0.0, 1.0);
        if (LuminalRayAO_View == 49)
        {
            if (evidence.x == 1.0) return float4(0.6, 0.35, 0.0, 1.0); // near only
            if (evidence.x == 2.0) return float4(0.3, 0.0, 0.7, 1.0); // far only
            if (evidence.x == 3.0) return float4(0.45, 0.45, 0.45, 1.0); // incomplete local cue
            if (evidence.x == 4.0) return float4(0.2, 0.4, 0.8, 1.0); // neutral trend
            if (evidence.x == 5.0) return float4(1.0, 0.0, 0.0, 1.0); // opposite trends
            if (evidence.x == 6.0) return float4(0.0, 1.0, 0.0, 1.0); // endpoint admitted
            if (evidence.x == 7.0) return float4(0.8, 0.55, 0.1, 1.0); // weak agreement or mass
            if (evidence.x == 8.0) return float4(0.5, 0.1, 0.6, 1.0); // unsupported or contradictory endpoint
            return float4(0.0, 0.0, 0.0, 1.0);
        }
        float signal = saturate(evidence.x);
        if (LuminalRayAO_View == 43 || LuminalRayAO_View == 44)
            signal = 0.5 + 0.5 * evidence.x / (1.0 + abs(evidence.x));
        if (LuminalRayAO_View == 46) signal = 0.5 + 0.5 * clamp(evidence.x, -1.0, 1.0);
        if (LuminalRayAO_View == 51) signal = sqrt(saturate(evidence.x));
        // Signed raw endpoint headroom, independent of admission, share and scene guide.
        if (LuminalRayAO_View == 54)
            return float4(saturate(max(evidence.x, 0.0) * 8.0), saturate(max(-evidence.x, 0.0) * 8.0), 1.0, 1.0);
        return float4(signal, signal, 1.0, 1.0);
    }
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
    if (LuminalRayAO_View >= 28 && LuminalRayAO_View <= 36)
    {
        // Blue distinguishes valid zero from absence. Signed metrics use a centered, monotonic display mapping.
        if (evidence.w < 0.5) return float4(0.0, 0.0, 0.0, 1.0);
        float signal = LuminalRayAO_View >= 34 ? 0.5 + 0.5 * evidence.x / (1.0 + abs(evidence.x)) : saturate(evidence.x);
        // The normalized admitted weight can be very small even on valid rays.
        // A monotonic, endpoint-preserving display curve lifts weak weights without clipping.
        if (LuminalRayAO_View == 30)
        {
            float gain = clamp(LuminalRayAO_WeightViewGain, 1.0, 512.0);
            signal = gain * signal / (1.0 + (gain - 1.0) * signal);
        }
        return float4(signal, signal, 1.0, 1.0);
    }
    float centerDepth = CAMERA_OBSCURA_LoadDepth(uv);
    // Use the stored brightness directly so that highlight and shadow remain complementary
    // even after the RGBA16F working field rounds the mean brightness.
    float rawShadow = LuminalRayShadowFade(evidence.z);
    // Apply a single global mix after selecting raw or concordant brightness.
    float selectedShadow = rawShadow;
    if (LuminalRayAO_ConcordanceApply() && evidence.z >= 0.0)
    {
        float candidateShadow = LuminalRayShadowFade(direction.w);
        float2 feathered = LuminalRayAO_FeatherShadow(uv, rawShadow, candidateShadow, evidence, direction, centerDepth);
        selectedShadow = LuminalRayAO_ApplicationShadow(rawShadow, feathered.x, LuminalRayAO_ConcordanceApplicationGain);
    }
    float darkening = LuminalRayAO_ApplyFade(selectedShadow, source, direction.z,
        LuminalRayAO_View == 0 || LuminalRayAO_View == 2 || LuminalRayAO_View == 16);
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
    pass SceneReference
    {
        VertexShader = PostProcessVS;
        PixelShader = LuminalRayAO_SceneReferencePS;
        RenderTarget0 = LuminalRayAO_SceneTexture;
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
