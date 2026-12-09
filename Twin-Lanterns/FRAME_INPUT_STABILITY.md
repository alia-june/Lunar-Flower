# Owned-input stability update

Promoted 2026-12-09 across all eight runnable builds. [Current downloads](../downloads/README.md)
include this update; the Cracked Crystal and Default aliases select it.
The reference was the supplied FFMCCCP R016 lab. No lab tone mapping, chromatic
recurrence, periphery processing, exposure changes, or manual depth decoder was
imported into Twin Lanterns.

Every runnable family member now begins with a full-screen capture into its own
RGBA32F color and RG32F raw-depth/validity textures. All subsequent input samples
come from those textures at explicit LOD 0. The capture clears and overwrites both
targets every technique invocation; absent, NaN, infinite, or out-of-range raw
depth writes `(-1, 0)`. Filtering through invalid depth cannot manufacture confident
geometry. Each build uses distinct texture names. No previous-frame data is read.

This means one ReShade technique invocation, **not proof that game color and depth
belong to the same rendered frame**. Frame generation/upscaling can deliver an
already mismatched pair. This patch cannot reconstruct correct depth for a generated
frame or synchronize an incorrect host buffer selection. Test with generation and
upscaling disabled first, then each enabled independently at the same camera position.

ReShade's CC0 depth helper is adapted with its UV flip, mirror, scale, offset,
multiplier, logarithmic/reversed-Z and linearization order intact. Raw depth is
filtered before decoding; this avoids replacing the original policy with filtered
linear depth. Twin retains LINEAR sampling. OSCO's separate patch retains its POINT
raw-depth sampler and existing reciprocal decoder. Numerical validity does not
establish that ReShade selected the correct scene depth buffer.

The input snapshot uses output dimensions. With a differently sized source depth
buffer, copying/resampling can change its footprint; exact original sampling parity
is only expected at matching dimensions. This is not an upscaler alignment fix.

## Coverage

| Runnable source build | Total declared passes after patch |
| --- | ---: |
| Bounce-Lab | 7 |
| Cracked-Crystal | 8 |
| Direction-Lab | 5 |
| Fidelity-Overdrive | 5 |
| Full-Resolution-Dual-Ray-Alpha | 6 |
| No-Voxel | 5 |
| Provider-Performance | 7 |
| Stable-1.4 | 5 |

Cracked Crystal lists eight declared passes; disabling its normal-cache compile
switch removes one. API 0.1.0 is a frozen SDK snapshot with no runnable effect and
is unchanged. Historical release ZIPs and old experiment branches remain
available. The current Cracked Crystal and Default aliases have been updated. Sampling/Overbuilt/Spoke-Lab releases
superseded by Cracked Crystal retain their historical archives.

## Cost

Each enabled technique adds one capture pass and 24 bytes per output pixel:
47.46 MiB at 1920x1080, 84.38 MiB at 2560x1440, 189.84 MiB at 3840x2160,
excluding driver overhead. Two live samples and two target writes per pixel are
added when depth is available. OSCO Detail + Ink + Twin together allocate three
separate snapshot pairs. No FPS improvement or flashing fix has been measured.

## Validation and install

`tools/test_frame_inputs.py` executes extracted capture/read functions with CPU
texture shims for refresh, source precision, live-input mutation, invalid values,
and configured depth transformations. Existing transport tests exercise the same
lighting math. `tools/validate_frame_inputs.py` checks the depth adapter against an
external ReShade.fxh and runs the real ReShade FX frontend. It emits SM5 HLSL;
it does not invoke FXC/DXC, compile DXBC/DXIL, or execute on a GPU.

Promoted ZIPs install one variant at a time and retain its effect/technique IDs
and presets. Replace that variant's complete module (including the new header);
do not install another copy of the same effect under a second search path. ReShade.fxh
remains an external framework dependency. Historical ZIPs do not contain this patch.
