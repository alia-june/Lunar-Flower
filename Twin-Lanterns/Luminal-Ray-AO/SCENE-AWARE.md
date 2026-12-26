# Scene-aware tonal protection — v0.2.9

**Local opt-in candidate for games with existing ambient shading.** It follows the guided-detail architecture: captured source evidence, shared guidance, separately inspectable raw signal, applied contribution, final image. It does not attempt to recover or identify the game's original AO.

## User-directed behavior

- The darkest scene-relative areas should receive little or no **additional** darkening.
- Strong scene-relative highlights should also be protected.
- Additional ray-derived AO should be most available in the intermediate tones.
- Keep the existing effect exactly available when the toggle is off.

Enable **Scene Aware (Protect Existing Tonal Ends)** or load `Luminal-Ray-AO-SceneAware.ini`. Default is off in the effect and the reference/clay presets. Overall Strength remains the single user-controlled applied intensity; the new mode changes only tonal eligibility for that intensity.

## Current-frame shared reference

A new 1×1 RGBA32F target is written after owned color/depth capture and before the original primary march. Its single pixel evaluates a deterministic 32×32 grid of captured apparent luminance samples (1024 source-color reads per needed invocation, no ray, depth probe or additional full-screen working field). The coordinates cover the frame at cell centers. The reference pass is still scheduled with the toggle off, but it writes an unavailable sentinel without sampling when neither an applicable enabled/composited view nor a scene-reference diagnostic needs it.

For accepted luminance samples in [0,1], retain sampled min, max, mean m, and population standard deviation s (online centered moment). At least 512 usable samples are required. The robustly limited anchors are:

    L_low = max(sampled_min, m - 2*s)
    L_high = min(sampled_max, m + 2*s)

This is a deliberately simple moment-based estimator, not a percentile histogram, exact full-resolution minimum/maximum, exposure meter, or a lighting decomposition. The 2-sigma cutoff is a provisional choice to moderate sparse outliers. It may clip broad tails of asymmetric or multimodal luminance distributions. The apparent-luma definition is the same as the ray: clamped captured RGB with the established luma coefficients. HUD, letterboxing, sky, emissive pixels and post-processing may affect the estimate. No depth or semantic exclusion is implied. No temporal smoothing is implemented, so scene motion/cuts or autoexposure may move the anchors.

## Application

For receiver captured luminance L, compute the relative tonal position p, not a population percentile:

    span = L_high - L_low
    p = saturate((L - L_low) / span)
    gain = 4*p*(1-p) * saturate(span / 0.02)

The second factor avoids granting nearly constant color noise full authority; 0.02 is a provisional full-support span in the existing apparent-luminance units, not a calibrated physical threshold. Missing/unresolved reference (including span <= 1e-6) returns zero added shading in this opt-in protection mode rather than falling back to uncontrolled darkening. This does not change the original raw ray evidence.

| Relative tonal position | Guide in sufficiently contrasted scenes |
|---:|---:|
| 0 (relative shadow anchor or lower) | 0% |
| 0.10 | 36% |
| 0.25 | 75% |
| 0.50 | 100% |
| 0.75 | 75% |
| 0.90 | 36% |
| 1 (relative highlight anchor or higher) | 0% |

With the toggle **off**: appliedShadow = rawShadow * overallStrength, as before.

With the toggle **on**:

    rawShadow = 1 - observedRayBrightness    // only when observed
    appliedShadow = rawShadow * overallStrength * gain
    result = source * (1 - appliedShadow)

No color is brightened above its original source. At an unavailable ray the established no-shading behavior still applies. True black observed brightness remains valid raw full shadow, even if protected by the receiver guide. The optional clay mode and view 2 reflect the same applied coefficient. Views 3, 4, 5, 6, 7 and 8 retain their raw meanings; the new factor does not reroute or retime the ray, qualify geometry or change observation weights. All original guidance/diagnostics remain separate.

## New diagnostic modes

| View | Interpretation |
|---:|---|
| 37 | Scene Relative Luminance: red/green = p; blue = resolved coordinate |
| 38 | Scene Tonal Guidance: red/green = gain; blue = resolved coordinate |
| 39 | Scene Reference: full-screen constant RGB = lower anchor, mean, upper anchor |

Views 37–38 use black for unresolved position and pure blue for a valid zero. View 39 displays sampled anchors even when the scene is flat; an unavailable reference is black. All three diagnostics compute the reference even if the toggle, AO enable or overall strength is off. They never run the primary march.

## Evidence and open gates

- Bright and dim affine transforms of the same ramp give nearly identical relative guidance (maximum host absolute difference 7.10e-7 across the tested cases).
- On one dark-ramp receiver, raw AO reduced apparent source 0.2 to 0.153236; opting in retains 0.171175. The guide is 0.6164. Raw ray data is identical.
- At relative tonal anchors, extra shading is zero; the midpoint has unity guidance at sufficient reference span; a narrow range yields much weaker guidance.
- A 22,200-case extracted-CPU baseline compare preserves all 37 inherited views when scene mode is off; 4,736 on/off cases independently verify original raw payload, admitted sample stream, original read counts, and non-composite diagnostics. These tests are not native rendering.
- One additional 1×1 reference pass and texture (16-byte pixel payload before actual allocation overhead), one extra texture lookup on applied shaded pixels in the opt-in mode, no additional ray, no bounce, no spokes. Even disabled, the tiny pass is scheduled. Real GPU timing and register allocation, HDR behavior, native FX compilation and actual visual acceptance remain unmeasured.

This is supplemental tonal preservation based on apparent scene values, not a detector of baked or real-time AO, and not a physical inversion of the underlying renderer. Existing scene-aware concordance evidence does not drive this optional tonal weighting.
