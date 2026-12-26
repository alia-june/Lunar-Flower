# Geometry admission repair ledger

Operator evidence: prior Technique Test rendered full screen magenta, valid receiver depth diagnostic was good, actual geometry obstruction was black. No game capture/actual depth sample values supplied. Keep the diagnosis provisional.

- Preserved v0.2.0 as rollback.
- Replaced fixed absolute geometry thresholds with fractional receiver-relative depth thresholds; renamed uniforms so old settings cannot silently reinterpret units.
- Kept one march, anchored one existing location to the exact cue, tested segment discontinuity as well as local tangent, and derived tangent from two small on-line depth samples.
- Added raw cue gap, raw march gap, logarithmic depth, and cue admission diagnostics; no extra render targets.
- Verified 30,054 CPU assertions, including shallow depths, thin geometry and smooth low-depth slope; eight deliberate defects detected.
- Native ReShade compilation and game output remain an open gate. Prior magenta test is not a compile result for this revision.

Parent: alia-june/Lunar-Flower pinned Cracked Crystal commit 6cc82b44c5b89c215fa8a055c0180eef90f57843. The local candidate modifies no public source.

## v0.2.2 clay maquette extension

Operator requested clay maquette mode. Appended view 16 without changing the previous mode indices. Added approximate perspective-normal form shading, warm configurable material, a neutral invalid-depth backdrop, and independent form strength. Studio key is stylistic, not derived physical illumination. Same AO multiplication and original source-based light relief. No new ray or bounce. Original final composition remained unchanged.

Final tests: 30,071 CPU assertions; 11 deliberate defects detected. Native compilation and live visual acceptance remain pending.

## v0.2.3 direct measured fade

Operator rejected separately controlled shading: brightness of the primary ray determines the highlight/shadow blend percentage. Removed seven independent shading-amplitude/depth controls plus the clay form-strength control. Added a clay shadow endpoint. Retained geometry as a ray observation factor, not a final multiplier or positive-obstruction gate. Unobserved ray uses -1; valid black is zero. Composite rederives shadow from the stored brightness. Clay form lighting now occupies its own diagnostic and is never applied to ray-shaded clay. No new ray, pass, or working texture.

The source result blends toward black; clay blends between configurable endpoints. A valid ray may shade without measurable obstruction. A screen-space color-derived luminance proxy cannot separate albedo and physical lighting. Prior versions retained unchanged. Native FX compilation and live visual acceptance remain open.

Final tests: 30,086 extracted CPU assertions, 10,000 randomized cases, 12 deliberate defects detected.

## v0.2.4 overall strength

Operator reports excessive darkness and requests one overall strength control. Set default 0.30, selectable 0–1. Applied only in composite as rawShadow × saturated overall strength. The full previous ray response is restored at 1; zero skips march in final image and clay while preserving diagnostic operation. Clay blends toward its highlight endpoint by the same ratio. No additional passes, rays or render targets. The exact default is an initial tuning choice, not game-tested.

Final tests: 30,243 extracted CPU assertions and 15 deliberate defects detected. Native ReShade compile and game acceptance pending.

## v0.2.5 — angular definition (local diagnostic-only candidate)

Operator reserved the relationship between views pending evidence. Leave the original ray selection, march, stored luminal/shadow semantics and composite unchanged. Add unweighted march heading and independent centered depth/luminance gradients with separate magnitude views. All four paired taps must be valid; no missing direction is invented. All new modes skip the march. No extra probes relative to existing direction selection, no new textures or passes, no inferred physical agreement. 44,308 CPU assertions, 1,080 angular cases across three pixel aspect ratios, 20 detected mutations, and a 36,000-angle numerical encoding study. Native compilation and game evidence remain open.

## v0.2.6 — controlled boundary study and neighborhood diagnostic

Introduced a diagnostic-only 3x3 neighborhood derivative (four existing axial point taps plus four local corner point taps) with independent depth and luminance heading and magnitude views. The corner footprint extends to sqrt(2) times the cue radius, so increased observation coverage is not an equal-footprint comparison. No extra transport or march, no change to reference/clay presets or ordinary shading. Evaluated extracted functions on sharp/soft edges, linearly reconstructed raster edges at shifted sample phases, three cue radii, known ramps, missing corners, screen boundaries, symmetric blockers and narrow missed features. Mean hard-edge angular error on matched observations improved, but the worst error did not and mean raster displacement drift slightly increased. Concordance and ray-selector replacement remain reserved. Native testing open.

Validation complete: 167,450 extracted CPU assertions, 23 deliberate defects detected, 45,360 separate field-boundary cases and 8,640 candidate raster-shift pairs. Native FX compilation and live visual acceptance pending.

## v0.2.7 — first concordance instrumentation

Preserved the existing single ray and its effects. Added diagnostic-only weighted distance, dispersion, admitted weight, independently supported blocker/nonblocker sample means and share, observed ray contrast, local affine contrast prediction, and signed residual. Adopted the Guided Detail Reclamation architectural precedent of observable guidance and admission distinct from final application, without importing its effect-specific masks. Added 9,000 exact admitted-stream reducer cases; all 16,800 paired inherited host records match v0.2.6. View indices 0–27, math header and presets preserved. Validation covers missing depth, active ray without admitted weight, valid black, partial neighborhood, affine ramp, changing continuation, and diagnostic independence. No native FX compile, GPU timings, or game visual validation. No publication.

## v0.2.8 — admitted-weight diagnostic visibility

Operator reported dark Ray Admitted Weight output. Added a view-30-only, endpoint-preserving exposure transfer with default gain 128 and adjustable 1–512; unit gain restores v0.2.7 raw brightness. No change to the actual ray, raw metric, source/clay shading, or other views. 22,200 inherited paired host records identical with view 30 at unit gain and other views at non-unit gain. Native game appearance and GPU behavior remain pending. Local only.

Validation: 200,305 extracted CPU assertions; 36 deliberate defects detected; 22,200 exact paired host records.

## v0.2.9 — scene-aware tonal protection

Operator requested a scene-aware toggle for already-shaded games and selected protection of both relative tonal ends with intermediate-tone emphasis. Added one 1×1 current-frame reference pass, a 32×32 captured-luminance grid, moment-limited anchors, an optional receiver-tone composite guide and views 37–39. Toggle defaults off, raw ray selection/evidence/fade remain independent. Added scene-aware example preset. All 22,200 baseline comparisons with toggle off pass; 4,736 on/off inherited-view comparisons preserve admitted sample and raw signals. The 2-sigma outlier bound and span support 0.02 are provisional choices, not calibrated scene-analysis claims. Native FX compilation, game screenshot evaluation, and GPU timing remain open. Local candidate only.

Validation: 368,668 extracted CPU assertions; 44 deliberate defects detected; 22,200 exact paired host records and 4,736 paired on/off scene-guidance cases.
