# Luminal Ray AO — Concordance instrumentation, v0.2.7 / v0.2.8

**Local diagnostic candidate.** No production promotion or remote change. This is the next experimental step after the independent v0.2.6 angular fields and the local concordance simulation. It follows the observation, guidance, admission, applied contribution and inspection separation of [OpenSurface Camera Obscura Guided Detail](https://github.com/dastardlyrat/OpenSurface-CameraObscura-GuidedDetail). It does not transplant Guided Detail Reclamation's sharpening masks, same-surface restrictions or contribution ceiling into AO.

## Evidence contract

The original selected primary march, admission weight, geometric test and fade are unchanged. Let i index an existing admitted ray observation; w_i is exactly the original positive observation weight, l_i its captured apparent luminance, d_i its pixel distance, and b_i the original per-sample geometric obstruction signal. R denotes the configured reach after its existing clamp.

Define W = sum(w_i). Original ray brightness B = sum(w_i l_i)/W remains the sole raw highlight coefficient. If W <= 1e-6 the ray has no resolved brightness and every new diagnostic is unavailable. A valid zero is not absence.

New measurements:

- Mean observation distance, mu = sum(w_i d_i/R)/W.
- Distance spread, sigma = sqrt(sum(w_i (d_i/R - mu)^2)/W). Uses a weighted online variance recurrence for numerical stability; one sample has zero spread.
- Admitted weight = W/16, i.e. normalized against the scheduled sample count, not coverage or confidence.
- Blocker and nonblocker sample means partition the exact same observations according to b_i > 0 or b_i <= 0. Each conditional mean uses the original weights within that partition and retains its own unsupported sentinel. Blocker weight share is W_block / W. These are sample classes under the shader's current geometry test, not demonstrated light transport classes or counterfactual occlusion.
- Ray–receiver contrast C = B - L0, where L0 is receiver apparent luminance.
- Local affine contrast prediction P = dot(gradL, rayHeading) * mu * R. The gradient is the v0.2.6 luminance neighborhood derivative with complete support required. A complete zero derivative can predict zero; an incomplete neighborhood cannot predict anything. The gradient is not a physical light vector. Prediction is not clamped, because it is a linear extrapolation, not a new brightness estimate.
- Concordance residual Q = C - P. A large signed residual describes a discrepancy between the locally affine model and the weighted ray observations. It does not indicate why they differ or provide a calibrated error bound.

The two existing angular fields are still independent. A valid observation may exist with neither local heading resolved; the ray direction is itself chosen using local cues and therefore is not a statistically independent estimator. No imposed angular alignment, shadow-direction inference, ray rotation, gating of the composite, additional AO multiplier, spokes or bounce.

## Views appended without changing 0–27

| Index | Diagnostic | Units / validity |
|---:|---|---|
| 28 | Ray Mean Observation Distance | Fraction of reach |
| 29 | Ray Observation Distance Spread | Weighted population standard deviation, fraction of reach |
| 30 | Ray Admitted Weight | Original sum of weights / 16 |
| 31 | Blocker Sample Brightness | Conditional admitted mean; unavailable if subset weight <= 1e-6 |
| 32 | Nonblocker Sample Brightness | Conditional admitted mean; unavailable if subset weight <= 1e-6 |
| 33 | Blocker Sample Weight Share | Fraction of original admitted weight |
| 34 | Ray Receiver Contrast | Signed apparent luminance difference |
| 35 | Local Affine Contrast Prediction | Signed, unclamped extrapolated apparent luminance difference |
| 36 | Ray Minus Local Prediction | Signed observed-minus-predicted difference |

All views display black when unavailable. On valid metrics, blue = 1 and red = green = scalar. For 28–33 the scalar in v0.2.7 is the raw metric restricted to display range [0,1]; thus valid zero is blue, not black. In v0.2.8 view 30 alone uses the optional display curve below. For signed 34–36 the display scalar is 0.5 + 0.5*x/(1+abs(x)), giving a centered monotonic visualization, not a modifier. Raw metrics are stored in RGBA16F before display; this introduces quantization and real display capture may introduce color transforms. Do not read exact physical quantities from screenshot colors.

Views 28–34 add only arithmetic to the existing ray. Views 35–36 read four additional local corners if the ray was observed. Retain one existing traversal with at most 16 scheduled samples. Maximum trace depth reads for 35–36: receiver + four axial + two tangent + sixteen march + four corner = 27. All reuse the two working textures and three existing passes. No new setting or normal-path probe. Actual native instruction cost, register allocation, GPU timing and precision are open.

## Controlled witnesses

The exact v0.2.6 synthetic continuation witness was carried forward. Receiver luminance is 0.5; both local fields, ray heading, depth field and admitted distance weights remain unchanged.

| Metric | Dark continuation | Bright continuation |
|---|---:|---:|
| Observed ray brightness | 0.450499 | 0.765657 |
| Observed ray contrast C | -0.049501 | +0.265657 |
| Local affine prediction P | +0.288115 | +0.288115 |
| Residual Q | -0.337616 | -0.022458 |

A valid ray on the controlled affine texture ramp has zero host residual after the stable variance/mean computation. The unchanged sample stream can have depth coverage but no admitted brightness, and the two partitions can lack independent support even where the total mean is valid. Missing local corner support invalidates the prediction/residual only; it does not remove the independently valid observed contrast. Zero-strength or disabled composite does not alter diagnostic metrics.

An independent double-precision witness reducer consumes the actual extracted shader's admitted sample stream, compares six new raw metrics in 9,000 stress cases and measures maximum absolute host error 2.38419e-7. This tests accumulation on the existing sample model, not whether that model is physically true.

Comparison to v0.2.6 across 16,800 cases covering all inherited 28 views, 22 input scenes, varied reach, radius, camera-pixel scale, positions, enable and mix produced identical host display/evidence/direction, probe counts and admitted sample streams. CPU arithmetic records are not native FX equivalence. The shader now contains uniform diagnostic arithmetic branches and additional local variables; real GPU cost must be measured.

## Next question, reserved

Inspect how geometry and luminance coincide at actual admitted ray samples. Compare observed contrasts and support within each partition, plus the angular fields. Never assume the ray-wide obstruction maximum belongs to the sample that supplied the mean brightness. The diagnostic residual itself has no authority to increase or attenuate the effect. Concordance-driven modifications to the selection/composite remain unimplemented and require a separate controlled decision.

## v0.2.8: admitted-weight visibility

Operator reported that Ray Admitted Weight appears dark. The controlled flat affine-ramp witness had valid ray brightness with raw weight fraction 0.00688378. Division by the 16 scheduled samples correctly reports low admitted mass, but direct display makes useful weak observations difficult to inspect.

Introduce Ray Weight View Gain in Diagnostic Visibility, default 128, adjustable 1–512. For normalized weight x, display y = g*x/(1+(g-1)*x). This is a strictly ordered transfer for positive gain, preserving zero and one without clipping; gain 1 restores the raw view. At the witness value, default gain displays approximately 0.4701 rather than 0.00688 in red/green; blue retains validity. Gain is display-only. Black remains unavailable; zero with validity remains blue.

No change to shading, admission weights, diagnostic storage, ray selection, render passes, or other views. 22,200 paired host comparisons against v0.2.7 across all 37 modes match exactly with view 30 at gain 1 and other modes at raised gain. Native appearance/performance remain unverified.

## v0.3.0 successor

The retired secondary-ray experiment is preserved offline. The newer single-ray concordance implementation is defined in [ONE-RAY-CONCORDANCE.md](ONE-RAY-CONCORDANCE.md). The historical diagnostics above remain unchanged; the optional application law is separate.
