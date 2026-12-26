# Luminal Ray AO — angular definition and evidence, v0.2.5

The v0.2.5 local study is retained in this provisional public v0.2.6 candidate. Concordance reserved.

## 1. Distinguish three quantities

Use pixel-space coordinates with +X right and +Y down. The angle is atan2(Y, X), clockwise from the right; wrap to [0, 360) degrees. Up = 270 degrees. Equal sampling distance is in pixels, not UV or reconstructed world angle.

- **Selected march heading:** the actual direction of the original one-ray traversal. When geometry supplies the strongest cue the current selector picks a cardinal axis; when it uses a light gradient it can select a continuous heading. This is the traversal direction, not incident light propagation.
- **Depth-gradient heading:** points toward the locally nearer depth, estimated from two opposed horizontal and two opposed vertical local probes. This is a derivative, not proof of a geometric occluder.
- **Luminance-gradient heading:** points toward increasing source-frame luminance, estimated independently from those local positions. This is not a physical incident-light vector.

The existing luminal-direction (6) and shade-direction (7) views retain the same selected march vector, weighted by ray brightness or raw shadow respectively. Their apparent colors and intensity alone are not independent angles. There is no inferred relation between the new fields.

Both new gradients use a complete four-probe cross on valid depth, at radius r pixels:

    depthDifference = (depthWest-depthEast, depthNorth-depthSouth) / receiverDepth
    luminanceDifference = (lumaEast-lumaWest, lumaSouth-lumaNorth)
    gradient = difference / (2*r)
    magnitude = length(gradient)
    heading = gradient / magnitude

Receiver-depth normalization uses the existing numerical floor 1e-6. Minimum derivative magnitudes are 1e-6 for relative depth per pixel and 1e-5 for apparent luminance per pixel. These are numerical admission choices, not calibrated confidence thresholds. Below them there is no resolved heading. Missing support invalidates the cross; a zero gradient in a complete cross is not proof of no obstruction or no illumination. Magnitudes are in different units and must not be compared directly.

## 2. Read the diagnostic views

19 unweighted selected march heading; 20 depth-gradient heading; 21 luminance-gradient heading. For a valid vector red=(X+1)/2, green=(Y+1)/2 and blue=1. Black indicates unavailable heading. Decode only calibrated linear values, not display-color-corrected screenshots.

22 depth gradient magnitude and 23 luminance gradient magnitude: both use a display-only gain of 100 and clamp to [0,1]. This gain is not a common physical scale. Use the associated heading view to distinguish absence of a resolved direction. Diagnostics reuse the existing evidence target, skip the only march, require no new passes or textures. The four local cue probes are not spokes.

## 3. What the controlled evidence establishes

1,080 analytic ramp cases: 360 headings across each of three pixel aspect ratios. Ground truth is separately specified for the depth ramp and the luminance ramp. Maximum floating-point CPU fixture errors:
- Selected cardinal heading for known depth gradient: 45 degrees.
- Continuous depth-gradient heading: 0.000539585 degrees.
- Continuous luminance-gradient heading: 0.0000939151 degrees.

A separate 36,000-angle numerical encoding trial measures maximum half-float unit-vector round-trip error 0.0192 degrees (rounded up) and hypothetical linear RGB8 diagnostic capture error 0.3071 degrees. Neither figure is a GPU color-space or real-scene accuracy measurement.

The same fixed blocker with altered source color can give agreeing or opposing depth and luminance headings. Opposing blockers can cancel the depth gradient while still admitting a primary ray. A luminance-only gradient can exist on flat geometry. Incomplete crosses reject heading. These counterexamples show why absence, agreement or opposition is not a physical conclusion. The original shaded output remains unchanged; improving the selected cardinal ray is not yet enacted.

## 4. Next accuracy tests, before concordance

- Hold camera and input fixed. Inspect the three heading views separately with depth validity, depth gradient magnitude, luminance gradient magnitude, geometric obstruction, observed brightness and raw shadow.
- Test known ramps and diagonal discontinuities, narrow separate occluders, soft and high-contrast material edges, screen boundaries, and different cue radii.
- Repeat across resolution/aspect ratio and compare angle stability under small camera displacements. Record raw evidence and distinguish near-zero gradient from missing support.
- Do not use the depth angle to rotate the luminance angle, or the luminance angle to assert a physical shadow angle. Keep the current selector until measured evidence justifies a replacement. Concordance is a later research deliverable, not an enforced computation.

The two ray-weighted views, the two local gradient views, and the actual ray heading are separate evidence displays with different semantics. A physically meaningful angular relationship remains unresolved. Native compilation, actual in-game quality, GPU timing and cross-method comparison remain open.

## v0.2.6 continuation

The next candidate adds optional views 24–27 for the neighborhood derivative and its magnitude. It preserves the v0.2.5 cross views, original ray selector and all shading behavior. See [EDGE-ACCURACY.md](EDGE-ACCURACY.md) for the new controlled stress evidence. No concordance has been enacted.
