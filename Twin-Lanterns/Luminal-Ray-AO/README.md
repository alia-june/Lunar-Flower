# Lunar Flower — Luminal Ray AO v0.2.9

**Local scene-aware candidate — v0.2.9.** Provisional first-pass illumination-coupled shading and diagnostic instrument. Optional scene-relative tonal protection preserves existing relative shadows and highlights, concentrating supplemental shading in intermediate tones. The original ray and raw fade are unchanged; the toggle defaults off. See [SCENE-AWARE.md](SCENE-AWARE.md) for the new mode and [CONCORDANCE.md](CONCORDANCE.md) for the independent ray diagnostics.

## Angular definition — evidence before concordance

The existing luminal-direction and shade-direction views share the selected outward screen-space march heading; they differ only in signal weighting. Neither establishes an actual physical light direction. The new local angular diagnostics do not enforce agreement or opposition between depth and luminance observations and do not modify the chosen march.

See [ANGULAR-DEFINITION.md](ANGULAR-DEFINITION.md) for coordinates, diagnostic semantics, accuracy evidence, counterexamples and the reserved concordance. A gradient heading is not an obstruction measurement or light-source reconstruction. See [EDGE-ACCURACY.md](EDGE-ACCURACY.md) for the new hard/soft edge and raster-phase comparison; no new geometry–luminance relationship is asserted.

## Direct ray shading

There is exactly one adaptive primary march, with no spokes, secondary bounce, GI contribution, or independent AO shading kernel.

The ray measures the weighted mean of visible source-frame luminance admitted along its selected direction:

    rayBrightness = sum(sampleLuminance * observationWeight) / sum(observationWeight)
    highlight = saturate(rayBrightness)
    shadow = 1 - highlight

The weight reflects ray interval, geometry, distance and nearer obstruction. It determines what the ray observes; it does not independently scale the final fade. A valid ray with brightness 0.75 means exactly 75% raw highlight and 25% raw shadow. A valid zero means 100% shadow. No observation is represented by -1 and leaves the source unchanged. The final blend is calculated from the stored brightness, ensuring complementary coefficients after half-float rounding.

| Ray brightness | Highlight | Shadow |
|---:|---:|---:|
| 0% | 0% | 100% |
| 25% | 25% | 75% |
| 50% | 50% | 50% |
| 75% | 75% | 25% |
| 100% | 100% | 0% |

## Overall Strength

**Default: 0.30 (30%).** With Scene Aware off, a single composite-only control adjusts the effect's visibility without altering ray direction, brightness, geometry, or raw shadow measurements.

    appliedShadow = shadow * saturate(overallStrength)
    result = source * (1 - appliedShadow)

With Scene Aware off, zero means original source (no march in Final Image); one restores v0.2.3 exactly. A completely black observed ray at the default leaves 70% of source RGB. At 75% measured illumination, the raw shadow remains 25%, and the default strength applies 7.5% shadow. This is a uniform linear blend between the unmodified source and the complete ray-driven result, not a new curve, separate AO term, lighting relief, or obstruction gate.

The removed coupling, relief, hard darkening ceiling, and depth-fade controls remain removed. No geometry or coverage multiplier remains in the final composite. Geometry influences observation selection, but a valid illumination ray may shade even with zero geometric obstruction.

Final Image blends the original source with black by the applied shadow fraction. It never adds brightness, and preserves alpha. Ray brightness is apparent captured color luminance, not isolated physical illumination: dark material may resemble shadow. Uniform flat regions with no directional cue skip the ray and remain unchanged.

## Scene Aware (Protect Existing Tonal Ends)

**Default: off.** Enable for games with existing AO or baked shading, or load `Luminal-Ray-AO-SceneAware.ini`. Use the captured frame's shared scene-relative tonal range. Darkest and brightest relative receivers are protected, intermediate tones retain a larger proportion of the supplemental ray shading. A dim scene can have a relative highlight at low absolute luminance.

The raw brightness-to-shadow complement stays unchanged; appliedShadow is optionally multiplied by the scene tonal guide. Missing or effectively uniform reference cannot authorize extra shading in this opt-in mode. This is not a detector of existing AO. See [SCENE-AWARE.md](SCENE-AWARE.md).

## Clay Maquette (Ray Fade)

Select Output view 16 or the supplied Clay preset. The clay material is independent of source RGB as albedo, but the ray still derives illumination from captured source color.

    clay = highlightColor * (1 - appliedShadow) + shadowColor * appliedShadow

Default highlight = (0.74, 0.70, 0.65); default shadow = (0.12, 0.11, 0.10). These are material endpoints, not modifiers of the fade percentage. Unknown ray, disabled shading, or zero overall strength shows the highlight endpoint. Invalid depth displays neutral charcoal.

The previous simulated studio lighting is moved to **Clay Form Study (Diagnostic)**, view 17. It reconstructs approximate perspective normals and uses a fixed studio key; it does not march or influence the actual ray shading. The approximate vertical FOV control is relevant only to this diagnostic. No extra pass or texture.

## Install and verify

Extract outside the shader search path and merge the contained reshade-shaders folder, replacing the existing lunar_flower_luminal_ray_ao folder. Preserve the installed ReShade.fxh and working RESHADE_DEPTH_* settings. Technique and effect IDs are unchanged; the public parent effect is not overwritten. Use Luminal-Ray-AO-Reference.ini (Final Image) or Luminal-Ray-AO-Clay.ini.

| View | Meaning |
|---:|---|
| 0 | Final Image |
| 1 | Source |
| 2 | Shadow Fade (Applied %), white = full shadow |
| 3 | Ray Shadow (Raw %), before overall strength and enable switch |
| 4 | Geometric Obstruction, separate evidence |
| 5 | Ray Brightness (Highlight %), white = full highlight |
| 6 | Luminal Direction, color encodes direction and brightness |
| 7 | Shade Direction, color encodes direction and shadow |
| 8 | March Coverage |
| 9 | Depth Validity |
| 10 | Active Ray |
| 11 | Technique Test (Magenta), deliberately covers the screen |
| 12 | Depth Cue Gap (100x) |
| 13 | March Gap (100x) |
| 14 | Depth Value Log |
| 15 | Cue Admission |
| 16 | Clay Maquette (Ray Fade) |
| 17 | Clay Form Study (Diagnostic) |
| 18 | Ray Observation Valid, white = observed even if black |
| 19 | Selected March Heading, unweighted RG vector and blue validity |
| 20 | Depth Gradient Heading, increasing closeness |
| 21 | Luminance Gradient Heading, increasing apparent brightness |
| 22 | Depth Gradient Magnitude (100x display gain; normalized depth per pixel) |
| 23 | Luminance Gradient Magnitude (100x display gain; captured luminance per pixel) |
| 24 | Depth Neighborhood Heading |
| 25 | Luminance Neighborhood Heading |
| 26 | Depth Neighborhood Magnitude (100x) |
| 27 | Luminance Neighborhood Magnitude (100x) |
| 28 | Ray Mean Observation Distance (fraction of reach) |
| 29 | Ray Observation Distance Spread (fraction of reach) |
| 30 | Ray Admitted Weight (sum / 16) |
| 31 | Blocker Sample Brightness |
| 32 | Nonblocker Sample Brightness |
| 33 | Blocker Sample Weight Share |
| 34 | Ray Receiver Contrast (signed) |
| 35 | Local Affine Contrast Prediction (signed) |
| 36 | Ray Minus Local Prediction (signed) |
| 37 | Scene Relative Luminance |
| 38 | Scene Tonal Guidance |
| 39 | Scene Reference (RGB low/mean/high) |

**Ray Weight View Gain (Diagnostic Visibility):** default 128, range 1–512. Only view 30 is brightened, using an endpoint-preserving display curve; 1 exactly restores the unmodified normalized weight display. The stored raw weight and admitted samples are invariant. No effect on brightness, geometry, shading, or any other view.

New views encode a valid metric with blue = 1; unavailable is black. Signed metrics use a centered display mapping, not shading strength. See [CONCORDANCE.md](CONCORDANCE.md) for the exact decoding and interpretation.

For troubleshooting, first verify view 18 and compare views 5 and 2. At valid observed pixels brightness plus **raw shadow** (view 3) is one (within storage/arithmetic precision); view 2 shows raw shadow multiplied by Overall Strength and, when enabled, Scene Aware tonal guidance. Raw diagnostics remain available even at zero strength. View 5 alone cannot distinguish valid zero light from unavailable light. View 4 is not the attenuation multiplier. Check views 9, 14, 12, 15, 10 and 13 if observed rays are missing; valid depth alone does not guarantee useful depth variation. Relative Obstruction Bias and Shoulder adjust geometry admission, not the fade law.

## Geometry and cost retained

The v0.2.1 relative depth correction stays: positive receiver-relative gap, local line tangent, previous-segment discontinuity, and one scheduled march sample aligned to the cue radius. Depth bias defaults to 0.00025, shoulder 0.004. Local direction taps select one ray rather than create multiple traversals. No fabricated indirect lighting.

Four passes (including a 1×1 shared scene-reference pass), one primary march with at most 16 scheduled positions, up to four local cue probes and two tangent probes in the normal shading path. Views 24–27 use four additional local corner taps, with no march; they require a complete 3x3 neighborhood. Views 28–34 reuse the original march observations. Views 35–36 add four corner taps only for a valid observed ray; they require complete local support. No normal-path ray probe is added. Scene-aware mode evaluates a shared 32×32 frame sample grid (1024 color reads for the needed reference) and one reference lookup per shaded output pixel; scene inspection views 37–39 do not march. With the toggle off the reference pass performs no source reads outside those diagnostics. One receiver depth read plus the march and local probes. Two RGBA16F working fields and owned RGBA32F color/RG32F depth captures; estimated 140.63 MiB at 1440p, not measured VRAM. The form-only diagnostic does not march. No native performance measurement.

## Reproducible tests

Run Python 3 and g++:

    python3 tests/run_validation.py
    python3 tests/run_mutations.py
    python3 tests/measure_angular_encoding.py
    python3 tests/compare_baseline.py ../Luminal-Ray-AO-v0.2.8

Actual shader functions are extracted and adapted to host vector types and synthetic frame inputs. Tests include shallow and thin geometry, no-obstruction directional gradients, absent versus black light, exact endpoints at unit strength, complementary raw fade, overall blend and its zero-strength bypass, raw diagnostic invariance, and clay isolation. See evidence/VALIDATION.json, evidence/MUTATIONS.json and evidence/PRESERVATION.json. These are CPU/static results, not GPU shader compilation or game screenshots.

Local derivative of alia-june/Lunar-Flower Cracked Crystal, pinned commit 6cc82b44c5b89c215fa8a055c0180eef90f57843. No public repository publication.
