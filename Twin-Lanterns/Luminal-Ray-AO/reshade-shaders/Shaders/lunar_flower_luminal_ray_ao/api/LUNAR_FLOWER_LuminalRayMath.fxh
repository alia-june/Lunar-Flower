#ifndef LUNAR_FLOWER_LUMINAL_RAY_MATH_FXH
#define LUNAR_FLOWER_LUMINAL_RAY_MATH_FXH
// SPDX-License-Identifier: MIT
// The original depth derivative policy prefers the smaller one-sided difference.
float LuminalRayDerivative(float negative, float center, float positive, float negativeValid, float positiveValid)
{
    // A one-sided valid neighbor still establishes a slope.
    float backward = center - negative;
    float forward = positive - center;
    if (negativeValid > 0.5 && positiveValid > 0.5)
        return abs(backward) < abs(forward) ? backward : forward;
    if (negativeValid > 0.5) return backward;
    if (positiveValid > 0.5) return forward;
    // Missing neighbors do not establish a slope.
    return 0.0;
}
float LuminalRayRelativeGap(float expectedDepth, float sampleDepth, float receiverDepth)
{
    // Normalize by the actual receiver depth, not an absolute depth interval.
    // This supports games whose useful linear depth is very close to zero.
    return max(expectedDepth - sampleDepth, 0.0) / max(receiverDepth, 0.000001);
}
float LuminalRayGeometry(float relativeGap, float bias, float shoulder, float distancePixels, float reachPixels)
{
    // A relative depth gap is required; a dark color cannot create geometry.
    float height = saturate((relativeGap - max(bias, 0.0)) / max(shoulder, 0.000001));
    // Proximity remains a separate geometric factor.
    return height * saturate(1.0 - distancePixels / max(reachPixels, 0.000001));
}
float LuminalRayInterval(float sceneDepth, float lower, float upper)
{
    // The parent's linear interval feather, with the same one-eighth shoulder.
    float feather = max((upper - lower) * 0.125, 0.000001);
    float enter = saturate((sceneDepth - lower + feather) / (2.0 * feather));
    float leave = saturate((upper + feather - sceneDepth) / (2.0 * feather));
    return enter * leave;
}
float LuminalRayLight(float weightedLight, float observedWeight)
{
    // A negative sentinel distinguishes unavailable evidence from valid black light.
    if (observedWeight <= 0.000001) return -1.0;
    // The ray's mean brightness is the coefficient. Support does not scale it.
    return saturate(weightedLight / observedWeight);
}
float LuminalRayShadowFade(float rayBrightness)
{
    // Unknown observations have no authority to modify the image.
    if (rayBrightness < 0.0) return 0.0;
    // No strength, relief, geometry multiplier, artistic cap, or depth fade.
    return 1.0 - saturate(rayBrightness);
}
float LuminalClayForm(float normalKeyAgreement)
{
    // Separate diagnostic studio visualization, not used in ray-shaded clay.
    return 0.42 + 0.58 * saturate(normalKeyAgreement);
}
// Diagnostic-only centered gradient: signed unit heading, magnitude per pixel, validity.
float4 LuminalRayAngularCue(float2 difference, float radius, float completeCross, float epsilon)
{
    // Both opposite pairs must be present. Missing observations are not neutral votes.
    if (completeCross < 0.5) return float4(0.0, 0.0, 0.0, 0.0);
    // The four taps lie at equal pixel distances, not equal UV distances.
    float2 gradient = difference / max(2.0 * radius, 0.000001);
    float magnitude = length(gradient);
    // A numerically resolved gradient is a heading, not a physical light direction.
    if (magnitude <= epsilon) return float4(0.0, 0.0, magnitude, 0.0);
    return float4(gradient / magnitude, magnitude, 1.0);
}
// Local 3x3 derivative prototype. It is not part of the primary ray selector.
float4 LuminalRayStencilCue(float2 cardinalDifference, float2 cornerDifference, float radius, float completeNeighborhood, float epsilon)
{
    // Weight the cardinal differences by sqrt(2); preserve their linear-ramp scale.
    // The corners provide two more paired differences per axis at the same axial span.
    float cardinalWeight = 1.41421356237;
    float2 equivalentDifference = (cardinalDifference * cardinalWeight + cornerDifference) / (cardinalWeight + 2.0);
    // The original admission policy gives unsupported or unresolved headings no vote.
    return LuminalRayAngularCue(equivalentDifference, radius, completeNeighborhood, epsilon);
}
// Scene awareness is an opt-in composite guide, independent of the primary ray.
float LuminalRayScenePosition(float receiverLight, float4 reference)
{
    float span = reference.z - reference.x;
    // Absent, flat or nonfinite reference cannot define a relative highlight or shadow.
    if (!(reference.w >= 0.5 && span > 0.000001 && receiverLight >= 0.0 && receiverLight <= 1.0)) return -1.0;
    return saturate((receiverLight - reference.x) / span);
}
float LuminalRaySceneGuide(float position, float4 reference)
{
    // No resolved tonal coordinate: protect the source from supplemental shading.
    if (position < 0.0) return 0.0;
    // Narrow-range noise should not suddenly gain full shading authority.
    float rangeSupport = saturate((reference.z - reference.x) / 0.02);
    // Symmetric end protection: zero at the tonal anchors, unity at their midpoint.
    return saturate(4.0 * position * (1.0 - position)) * rangeSupport;
}
#endif
