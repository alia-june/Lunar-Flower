# Twin Lantern — Cracked Crystal

Lunar Flower’s ReShade screen-space indirect-light project. Twin Lanterns gathers
light from visible surfaces, reconstructs it across compatible geometry, and
limits added light by the configured ceiling and remaining output-channel room.

**Public cross-repository research catalog:** [human research map](https://alia-june.github.io/research.html) · [machine-oriented discovery](https://alia-june.github.io/machine.html) · [structured public index](https://alia-june.github.io/research-index.json). This dated, read-only directory points to public entry points; it is not a runtime control, a substitute for current source verification, or permission to mine personal methodological profiles.

## Provisional development candidate — Luminal Ray AO v0.2.4

**Experimental public evaluation only — not promoted.** This branch adds one adaptive primary ray march with ray-brightness-driven directional shadowing, no spokes or additional bounce, a Clay Maquette mode and a single Overall Strength control (default 30%). Cracked Crystal remains the production default; its code and downloads are unchanged.

[Download provisional ZIP](downloads/provisional/Luminal-Ray-AO-v0.2.4-provisional.zip) · [SHA-256](downloads/provisional/Luminal-Ray-AO-v0.2.4-provisional.zip.sha256) · [Source, installation, controls and limitations](Twin-Lanterns/Luminal-Ray-AO/README.md) · [Validation evidence](Twin-Lanterns/Luminal-Ray-AO/evidence/VALIDATION.json).

30,243 extracted CPU assertions passed; 15 deliberate defects detected. Native ReShade compilation, visual acceptance in-game, and GPU timings are not established. This branch is not a production release.

## Twin Lantern — Cracked Crystal (default)

**[Download Twin Lantern — Cracked Crystal](https://raw.githubusercontent.com/alia-june/Lunar-Flower/main/downloads/Twin-Lantern-Cracked-Crystal.zip)**

[Install and controls](Twin-Lanterns/Cracked-Crystal/README.md)
· [Default preset](presets/Twin-Lanterns-Default.ini)
· [SHA-256](downloads/Twin-Lantern-Cracked-Crystal.zip.sha256)
· [All downloads](downloads/README.md)

The default is the owner-preferred **preset 04** configuration: three fixed
primary spokes, linear depth admission, cached donor normals, and two opposing
cached-first-light taps. **Indirect Light Strength is 2.0**. Bounce strength
remains 0.25, retention 0.5, and Maximum Added Light 0.20.

### Install

1. Extract the ZIP outside ReShade’s shader search folders.
2. Merge its `reshade-shaders` folder into your game. Replace an existing
   `lunar_flower_spoke_lab` folder rather than installing a second copy. Keep
   your installed `ReShade.fxh`.
3. Load **Twin-Lantern-Cracked-Crystal.ini** from the ZIP. It selects preset 04 and
   strength 2.0 automatically; old presets retain their saved values.
4. Enable **Lunar Flower - Twin Lanterns: Spoke Lab 2**. Keep the game’s working
   depth configuration and disable other Twin Lanterns techniques.

The input-stability update uses six lighting fields, two owned input textures
and eight passes. The second stage
reads calculated first light; it does not launch secondary ray marches. The
planned third stage and temporal spoke cycling are not implemented. The owner
prefers this configuration in Phantom Brigade; game response can differ.

The input-stability update adds fresh color/depth capture and invalid-depth
rejection while preserving the ray directions, lighting formulas and controls of
the prior Spoke Lab 2 configuration. It adds about **84.38 MiB at 1440p per enabled
effect**, plus capture bandwidth. It cannot repair game buffers already mismatched
by frame generation or upscaling.

[Update scope and resource cost](Twin-Lanterns/FRAME_INPUT_STABILITY.md)
· [Current validation](Twin-Lanterns/Cracked-Crystal/VALIDATION.json).
FX frontend and CPU checks do not establish native driver compilation, game
visual acceptance or GPU timing.

## Family downloads — input-stability update

All eight builds were promoted on 2026-12-09. Choose one variant; retain its
existing effect and technique IDs when replacing the installed module.

| Build | Promoted download |
| --- | --- |
| Bounce-Lab | [ZIP](downloads/Twin-Lanterns-Bounce-Lab-Input-Stability.zip) |
| Cracked-Crystal | [ZIP](downloads/Twin-Lanterns-Cracked-Crystal-Input-Stability.zip) |
| Direction-Lab | [ZIP](downloads/Twin-Lanterns-Direction-Lab-Input-Stability.zip) |
| Fidelity-Overdrive | [ZIP](downloads/Twin-Lanterns-Fidelity-Overdrive-Input-Stability.zip) |
| Full-Resolution-Dual-Ray-Alpha | [ZIP](downloads/Twin-Lanterns-Full-Resolution-Dual-Ray-Alpha-Input-Stability.zip) |
| No-Voxel | [ZIP](downloads/Twin-Lanterns-No-Voxel-Input-Stability.zip) |
| Provider-Performance | [ZIP](downloads/Twin-Lanterns-Provider-Performance-Input-Stability.zip) |
| Stable-1.4 | [ZIP](downloads/Twin-Lanterns-Stable-1.4-Input-Stability.zip) |

[All eight ZIPs in one collection](downloads/Twin-Lanterns-Family-Input-Stability.zip)
· [Original OSCO pair update](downloads/OSCO-Guided-Detail-Input-Stability.zip)
· [Historical packages and Fog Guard bundles](downloads/README.md#historical-packages).
Standalone promoted ZIPs do not bundle Fog Guard or Lazara.

[Lazara](https://github.com/dastardlyrat/Lazara-Reshade-Revival-Package)
· [Crystal Spider without Fog Guard](https://raw.githubusercontent.com/alia-june/Lunar-Flower/main/downloads/Crystal-Spider-Beta-standalone.zip)
· [Fog Guard V2 setup](development/fog-guard-v2/README.md)

## Gallery

[![Elden Ring with Lazara + Twin Lanterns](Twin-Lanterns/assets/twin-lanterns-gallery-04.png)](Twin-Lanterns/README.md#gallery)

*Earlier Elden Ring capture with Lazara + Twin Lanterns.*

[Gallery and complete comparison frames](Twin-Lanterns/README.md#visual-comparison)
· [Three-state comparison](Twin-Lanterns/assets/twin-lanterns-full-lazara-comparison.png)
· [Comparison evidence](Twin-Lanterns/assets/twin-lanterns-full-lazara-comparison.json)

The captures contain third-party game imagery, outside the MIT software grant.
Effect-state labels are user-supplied; the images do not establish isolated
shader performance or compilation success.

## Research and development

- [Fog- and light-aware shading](docs/FOG_AND_LIGHT_AWARE_SHADING.md): preserve
  atmospheric depth, light color and detail, informed by lessons from
  [miXSR_hexer, now defunct](docs/MIXSR_HEXER_RETIREMENT.md).
- [Shader development Mill](development/mill/README.md): source snapshots,
  working candidates, test evidence and packages.
- [Public API 0.1.0](Twin-Lanterns/API/0.1.0/): versioned ReShade FX include
  contract, [surface registry](Twin-Lanterns/API/0.1.0/PUBLIC_API.json) and
  [declaration reference](Twin-Lanterns/API/0.1.0/REFERENCE.md).
- [Lunar Flower AI Seed — theory index](theory/README.md): separate proposed
  AI architecture and the **proposed seven-gate profile**; [lineage contract](https://github.com/alia-june/ethical-and-intellectual-theory/blob/main/blue-prints/LUNAR_FLOWER_AI_SEED_EXPERT_SYSTEM_CONTRACT.md).
  Version route checked 2026-11-28: [pinned xOSG-1 Operations Contract](https://github.com/alia-june/ethical-and-intellectual-theory/blob/fa1de43c27557c9f4e277d8dd6fbd9fc96a46cae/blue-prints/gates/xOSG-1_OPERATIONS_CONTRACT.md)
  and [25 November ordered-clearance erratum](https://github.com/alia-june/ethical-and-intellectual-theory/blob/fa1de43c27557c9f4e277d8dd6fbd9fc96a46cae/blue-prints/gates/ERRATA_2026-11-25_ORDERED_CLEARANCE_ALPHA_LOCK.md). Gate Six clears sixth;
  Gate Seven — Alpha-Lock clears last after Gates One–Six clear in order for
  the same candidate and effect scope. This is proposed theory, not project
  adoption, operational instrumentation, or runtime production clearance.
  The [complete Gate 0 research](https://github.com/alia-june/ethical-and-intellectual-theory/tree/main/blue-prints/gates/gate-0)
  includes the eight accepted theoretical axioms, opt-in modular catalog, source
  ledgers, deferrals and unknowns. None is an implemented shader capability or
  an activated security control.

Twin Lanterns works with current-frame screen evidence. It cannot recover hidden
or off-screen geometry, and its depth-based lighting is an approximation rather
than complete GI. Added light is nonnegative and bounded; denoising and temporal
stabilization remain external effects. Each build documents its own resources,
validation and practical limits.

## License and authorship

[MIT License](LICENSE). Keep the copyright and license notice with copies or
substantial portions of the software.

Project direction and authorship: **alia june**. Documentation and validation
tooling were prepared with AI assistance under the author’s direction.

## Related alia-june repositories

- [ethical-and-intellectual-theory](https://github.com/alia-june/ethical-and-intellectual-theory) — Research ethics, consent, attribution, AI collaboration, and programming doctrine.
- [xOSG-prototype](https://github.com/alia-june/xOSG-prototype) — AI instrumentation, orchestration research, durable workspaces, language tooling, and deterministic computation.
- [this-repository-machine-interface](https://github.com/alia-june/this-repository-machine-interface) — Machine-readable repository orientation, JSON landing pads, ingress, launch, and egress.
