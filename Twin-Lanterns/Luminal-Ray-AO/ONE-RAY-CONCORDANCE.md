# One-ray concordance — v0.3.2 application candidate

## Retirement

The secondary investigation (v0.2.10–v0.2.14) is retired from the active development pathway by Operator instruction. The archives remain intact as experimental evidence. The latest game feedback was high cost without noticeable secondary image improvement. The new derivative starts from the v0.2.9 single-ray source, not the two-ray implementation. No repository or public release is changed.

## Observation and guidance

A primary ray still selects one outward screen-space direction and admits its original weighted samples. Let the existing observations be (distance d, apparent captured brightness L, weight w). The original brightness B = sum(wL)/sum(w) remains stored separately. Neither membership nor weight is changed.

The actual admitted distance extent [d_min, d_max] defines complementary distance profiles, avoiding a fixed cue-radius cutoff that would reject short but resolved rays. For each admitted sample define t = (d - d_min)/(d_max - d_min). The near weight is w × (1 - t), and the far weight is w × t. They are overlapping profiles of the same evidence, **not separate rays or independent groups**, and their mass sums to the original admitted weight. Each reduces to a weight W, weighted brightness mean L, weighted distance mean D, and validity. One resolved distance (extent at or below 0.0001 px) cannot establish a transition. A profile with weight at or below 1e-6 is unavailable; black brightness remains a valid observation.

To obtain these profiles in one traversal, accumulate the weighted distance and luminance means, distance variance and distance–luminance covariance using stable online moments. For mean distance μ, variance V, covariance C, mean brightness B, and total mass W, set a = μ − d_min and b = d_max − μ. Then:
 
    W_near = W × b/(a+b);  W_far = W × a/(a+b)
    L_near = B − C/b;      L_far = B + C/a
    D_near = μ − V/b;      D_far = μ + V/a

The formulas are algebraically identical to the complementary nonnegative distance weights; no additional reads or traversal are needed. Divisions require positive support; numeric bounds restrict profile brightness and mean distance to their valid ranges.

The local projected luminance derivative g = dot(crossGradient, rayHeading)/(2 × cueRadius) uses only the already sampled four axial cues. It requires complete depth-supported cross coverage. Geometry and luminance heading agreement is an independent diagnostic, not an enforced angular relationship or light-source reconstruction.

## Concordance and endpoint application

The measured brightness transition is O = farLight - nearLight. The local affine predicted transition is P = g × (farDistance - nearDistance). These are two descriptions of one scene, not statistically independent measurements.

v0.3.0 used a partial blend toward the near distance profile mean, attenuated by agreement and profile balance. Operator reported strong concordance across diagnostic outputs but a barely perceptible rendered image delta. This is a useful indication that the application amplitude needs investigation, not proof of physical accuracy.

v0.3.1 retains the original near/far profiles, cross cue and signed agreement, but reconstructs the nearest admitted endpoint using the existing weighted regression:

    slope = C / V
    estimatedEndpoint = B + slope × (d_min - μ)
    endpoint = clamp(estimatedEndpoint, observedMinLight, observedMaxLight)

C is weighted distance–brightness covariance, V weighted distance variance, B the weighted brightness mean, and μ the weighted mean distance. Accumulate minimum and maximum brightness during the original traversal. The fit is evaluated at the nearest *observed* distance, not extrapolated to the receiver or off-screen. It describes captured apparent luminance, not physical indirect light.

Admission requires:
- Valid raw brightness, two nonempty distance profiles with ordered centroid distances, complete local cross and a resolved nonzero observed/predicted transition.
- Same sign and agreement = 2 min(abs(O), abs(P)) / (abs(O) + abs(P)) of at least 0.5, i.e. mismatch no greater than 3:1.
- Each profile supplies at least 5% of the total profile weight.
- A supported fit with positive variance (>1e-8 px²), bounded to measured minimum/maximum and consistent with the sign of the observed transition.

These numerical gates are provisional. They authorize once, not repeated amplitude attenuation. The candidate is then:

    candidateBrightness = B + saturate(maximumShare) × (endpoint - B)
    shadow = 1 - candidateBrightness

If any gate fails, candidateBrightness = B exactly. The candidate lies between the primary mean and the bounded endpoint. The primary weighted mean and sample membership are unchanged. No unobserved tonal extremes, extra ray, second shadow factor or additional render target.

The default-off independent enable toggle and maximum share (default .75; test at 1.0) are retained. Overall Strength and Scene Aware apply exactly as before; v0.3.2 introduces a separate post-reconstruction application gain as documented below. Hard admission boundaries may create discontinuity/flicker that has not been evaluated on GPU. Composite-only candidate brightness reuses the active-ray channel of the existing direction target.

## v0.3.2 — independent signed application

Operator reported insufficient application after the bounded endpoint revision. The v0.3.1 candidate Bc remains the same evidence-derived brightness. Rather than raising the baseline AO or increasing the observed endpoint range, separate the strength of the correction from the primary shadow.

    primaryShadow = 1 - B
    candidateShadow = 1 - Bc
    applicationShadow = clamp(primaryShadow + gain × (candidateShadow - primaryShadow), 0, 1)
    appliedFade = OverallStrength × sceneGuide × applicationShadow

Gain is clamped to 0–8, default 4. Gain 0 gives the original primary-only fade; gain 1 gives the v0.3.1 result exactly. The default enable remains off. The master strength and scene guide are applied once after the bounded correction. Zero admitted difference remains exactly zero at every gain. This retains the original single-ray observation and its reconstructed endpoint; gain > 1 is an explicit artistic amplification of the signed shadow correction, not a new measured illumination estimate. It can exceed the observed light-range difference at the APPLICATION level, but never exceeds the available [0,1] shadow interval, nor the master strength. Higher gains can clip at the complementary endpoints; do not treat clamped plateaus as newly observed evidence.

At the same default-slope synthetic ramp settings, maximum share 1, overall strength .30, scene protection off:

| Pixel scale | v0.3.1 gain 1 | v0.3.2 gain 4 | Ratio |
|---|---:|---:|---:|
| 1080p | -0.00261641 | -0.0104657 | 4.00 |
| 1440p | -0.00337037 | -0.0134815 | 4.00 |
| 4K | -0.00565779 | -0.0226312 | 4.00 |

These are actual synthetic rendered-channel changes, not changes in view display gain. The tested correction is nonclipped. CPU tests also exercise both shadow endpoints, brightening and darkening, gain 0, gain 1, gain above range, master strength cap, no-evidence identity, scene protection, and actual same-frame paired output. No new texture or sampling pass.

## Inspection

| Output | Meaning |
|---:|---|
| 40 | Near profile brightness |
| 41 | Far profile brightness |
| 42 | Near profile fraction of admitted weight |
| 43 | Observed far minus near brightness |
| 44 | Local predicted change across profile centroids |
| 45 | Signed-trend agreement (0–1 after sign admission) |
| 46 | Signed dot product of independently measured depth and luminance headings, −1 to +1 |
| 47 | Candidate brightness; original if abstained |
| 48 | Same-frame actual rendered luma delta: red lighter, green darker, black zero; 32× display gain |
| 49 | Concordance status |
| 50 | Same-frame comparison: primary left, concordance right; aspect-correct letterbox |
| 51 | Actual candidate blend weight (configured share if admitted), square-root exposure |
| 52 | Bounded fitted endpoint (before admission) |
| 53 | Observed brightness range (maximum minus minimum) |
| 54 | Raw fitted endpoint minus primary; red lighter, green darker, blue validity; 8× display gain |
| 55 | Actual applied fade delta after master and scene guide, before receiver RGB; red lighter, green darker; 32× display gain |
| 56 | Pre-master application clipping: R = clipped fraction, G = retained fraction, B = validity; black = no requested correction |

For scalar views blue = valid, black unavailable; valid zero is blue. Signed transition views encode 0.5 + 0.5 × x/(1+abs(x)); the signed angle dot uses 0.5 + 0.5 × x. Status view uses black for absent primary; orange-brown near-only; purple far-only; gray incomplete local support; muted blue neutral trend; red opposed trends; green endpoint admitted; gold weak agreement/insufficient profile mass; violet unsupported or directionally contradictory endpoint. Green does not guarantee a large perceptual change: actual endpoint contrast, configured share, source brightness, overall strength and tone guidance determine the final output. View 48 distinguishes real output changes from possible angular or blend weights. View 54 shows the raw available difference even if the endpoint is subsequently rejected by admission.

Views 48, 50, 55 and 56 explicitly evaluate the candidate independent of the ordinary toggle. They respect the same maximum share, master enable, overall strength and Scene Aware settings, and compare the same source frame. View 48 measures post-composite apparent RGB luminance change, not physical radiance. View 55 isolates fade application from receiver brightness; view 56 reports requested-versus-bounded correction before master strength and scene guide. The view gains themselves are display-only, distinct from the application gain.

Use the provided Compare or Difference preset initially. Keep reach, cue radius, depth biases and ray slope unchanged to isolate the experiment. View 49 helps diagnose regions where the actual ray has insufficient near/far support. Do not try to manufacture agreement by forcing the control or interpreting red as occlusion.

## Performance boundary

The four full-frame RGBA32F secondary targets and secondary pass are absent, not merely toggled off. Relative to v0.2.14 this removes a nominal 225 MiB at 2560×1440 and 506.25 MiB at 3840×2160 in those four textures alone. Actual VRAM savings, GPU timings, shader occupancy and native compilation have not been measured. Concordance adds conditional arithmetic and local register values. The optional scene guide is unchanged. There is exactly one primary traversal (up to 16 scheduled positions) and the original depth/color probe set.

## Controlled comparison with v0.3.0

At the same synthetic affine ramp, same original admitted samples, default ray slope .16, maximum share 1 and Overall Strength .30:

| Pixel scale | v0.3.0 actual channel delta | v0.3.1 actual channel delta | Amplitude ratio |
|---|---:|---:|---:|
| 1080p | -0.00134206 | -0.00261641 | 1.95x |
| 1440p | -0.00140136 | -0.00337037 | 2.41x |
| 4K | -0.00150058 | -0.00565779 | 3.77x |

For the separate broad-support zero-slope ramp, original output .401469, previous candidate .396038, endpoint candidate .381015. The fitted endpoint was .489002, weighted primary .640515. These are synthetic CPU model effects, not a claim of perceptual improvement. Real effects remain limited by the actually observed luma range; a flat ray, weakly supported trend, low source brightness, or scene protection may still produce no visible difference. No artistic gain is introduced.

An independent two-pass double-precision oracle reconstructed bounded regression endpoints from the exact host witness stream in 215 valid cases, including six cases in which a fitted endpoint would otherwise exceed the observed brightness range. See validation and preservation receipts.

## v0.3.3 — guided spatial feathering

The first spatial treatment acts only on the admitted signed correction, before application gain. Write primary shadow (P_i), candidate shadow (C_i), correction (d_i=C_i-P_i). For a center with valid nonzero correction, four cardinal neighbors at the selected radius provide weights:

- Cubic depth support (1-3t^2+2t^3), where (t) is the symmetric relative depth gap divided by the selected tolerance and clamped to [0,1].
- The same cubic falloff for absolute primary brightness difference over a fixed 0.15 range.
- Nonnegative cosine agreement between normalized screen-space march headings.
- Reject invalid depth, missing brightness, missing heading and offscreen samples.

Multiply these factors to obtain (w_j). Opposite-signed neighbor corrections become neutral zero, not negative votes. The filtered correction is a linear blend from (d_i) to ((d_i+\sum_j w_j d_j)/(1+\sum_j w_j)), with user-controlled feather strength. This can borrow same-sign detail magnitude within admitted regions but cannot introduce a correction to a zero-admission receiver or reverse its sign. Then reconstruct the bounded candidate fade and apply the existing application gain, master strength and scene guide.

This is not a blur of scene color, the ray observation, or the entire AO field. Four cardinal taps limit sample cost but may leave orientation-dependent structures or a residual discontinuity at the exact admission boundary. There is no history buffer, new ray, or guarantee of temporal stability. Screen-space depth and heading are only proxies for surface compatibility; very thin or overlapping geometry can remain ambiguous.

| Output | Meaning |
|---|---|
| 57 | 32x actual final luminance delta between feathered and unfeathered, red brighter and green darker |
| 58 | Grayscale sum of admitted neighbor weights divided by four; black if absent or feathering inactive |
| 59 | Same captured frame, unfeathered left and feathered right, with normal master and scene guidance |

Feather strength 0 exactly restores previous application. Radius 1–4 pixels, default 2; relative depth tolerance 0.0001–0.02, default 0.004; strength default 0.75. The filter is evaluated only for valid admitted receivers with nonzero gain, master strength and feather strength. No extra texture allocations or traversal.
