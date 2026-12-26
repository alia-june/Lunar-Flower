# Angular boundary accuracy — v0.2.6

**Provisional public experiment; independent evidence. Concordance reserved.** Angular measurement refers to screen-pixel gradient heading, not incident-light direction or a geometric visibility integral.

## Experimental measurement

The v0.2.5 cross derivative samples opposite horizontal and vertical points at radius r. The new diagnostic uses the same four axial taps and four corner taps of a 3x3 neighborhood, at (±r, ±r). The corners extend the footprint to sqrt(2) r. There are eight point observations plus the receiver, **not eight ray marches or spokes**. Only views 24–27 execute the extra corner reads; no primary march is run in any of those modes.

For a scalar field f, let cardinal differences C=(E-W,S-N), corner differences K=(NE+SE-NW-SW,SE+SW-NE-NW). The tested derivative is:

    w = sqrt(2)
    gradient = (w*C + K) / ((2*w + 4)*r)

For nearer-depth direction, f is negative normalized depth; for apparent luminance, f is captured luminance. These are computed separately; their signs are not coupled. The normalization preserves the magnitude and heading of an ideal linear ramp. sqrt(2) was chosen as an intermediate axial weight for this experimental stencil; it is not a claimed universal optimum.

All eight neighbors must have valid depth and be on-screen. Low magnitude or incomplete support cannot produce a valid heading. The output uses the original RG heading and blue validity representation. Views 26–27 show magnitude with the same 100x display-only gain as views 22–23, in separate physical units.

## Controlled stress study

The extracted actual shader functions ran against known independent depth and luminance fields. There are 7,560 cases per field per scene family: 360 known angles, cue radii 2/6/12 pixels, seven edge offsets (0, 0.1, 0.25, 0.5, 0.75, 1 and 1.2 times radius). Soft transitions were three pixels wide. The raster case samples a binary edge on a shifted pixel lattice and linearly reconstructs it, an idealized model of the frame capture sampler. The two fields use separate headings; the comparison is **within each field against its own known reference**, never between the fields.

| Test | Matched cases | Cross mean error | Neighborhood mean error | Cross / neighborhood worst across their own resolved cases |
|---|---:|---:|---:|---:|
| Depth hard | 5316 | 17.16° | 8.39° | 44.75° / 44.75° |
| Luminance hard | 5316 | 17.16° | 8.39° | 44.75° / 44.75° |
| Depth soft | 6828 | 10.79° | 4.89° | 41.25° / 40.25° |
| Luminance soft | 6828 | 10.79° | 4.89° | 41.25° / 40.25° |
| Depth raster-linear | 6234 | 14.75° | 7.26° | 44.75° / 44.75° |
| Luminance raster-linear | 6226 | 14.82° | 7.30° | 44.75° / 44.75° |

Means use only cases where both methods resolved directions. For hard edges the cross resolves 5,316 of 7,560 cases, the neighborhood 7,248; this partly reflects its larger spatial support. It does not establish increased geometric visibility or an equal-footprint improvement.

### Raster-phase sensitivity

Separate trial: 4 subpixel shifts from a fixed zero-shift image, at fixed underlying edge orientation and distance, three radii and three offsets, 120 angles. Out of 4,320 candidate pairs per field, 3,888 have all four observations valid. Both fields in this synthetic sweep gave the same aggregate phase sensitivity:

| Measurement | Cross | Neighborhood |
|---|---:|---:|
| Mean absolute heading drift | 3.34° | 3.43° |
| Maximum absolute heading drift | 45.00° | 23.12° |

The mean drift is slightly worse, even though the maximum drift is lower. This is not a temporal stabilization technique and real camera motion is not modeled.

### Counterexamples and decision

- An invalid corner rejects the neighborhood while the cross may still be valid.
- Both derivatives can miss a narrow feature between taps.
- Opposing depth blockers can cancel the measured local gradient; a zero heading is not absence of occlusion.
- Edge and material transitions can be independently directed. Luminance and depth are not to be combined or labeled as opposing physical lighting vectors without evidence.
- The worst hard-edge angular error remains 44.75°. The candidate improves typical measured error but does not establish a per-pixel error bound, temporal stability, or superior behavior in every scene.

Retain the original primary ray selector and final shading. The new measurements are diagnostic only. Future work: test same-footprint estimators, explicit angle ambiguity/stability indicators, thin-surface cases, and calibrated in-game captures. No angular concordance is implemented.

Exact numerical records: [VALIDATION.json](evidence/VALIDATION.json), [ANGULAR_ENCODING.json](evidence/ANGULAR_ENCODING.json), [PRESERVATION.json](evidence/PRESERVATION.json). Native FX compilation, GPU timing and in-game visual accuracy are not established.
