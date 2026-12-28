# Screen-Space Lighting and Directional Shading Research

# Lunar Flower

**Light, shadow, and form.** ReShade shaders for screen-space indirect illumination and directional shading, developed by alia june.

> **Please support ReShade authors who design, write and troubleshoot their shaders without AI assistance or AI orchestration.**
>
> AI has helped me with my shader research and with this note. I’m building a personal, ad hoc theory of shader design by troubleshooting one implementation choice at a time.
>
> In Luminal Ray AO, can I soften the edge of a correction without blurring the underlying shadow? The Feather A/B view lets me compare both versions in the same frame. [Compare feathering](https://github.com/alia-june/Lunar-Flower/blob/ee3375941b785930ae57eb43b7f0899d28e574fa/Twin-Lanterns/Luminal-Ray-AO/README.md).

**Try these TOO…** [Clarity](https://github.com/BlueSkyDefender/AstrayFX/blob/master/Shaders/Clarity.fx) by Ioxa (my favorite effect) · [SweetFX](https://github.com/CeeJayDK/SweetFX) by CeeJay.dk · [qUINT](https://github.com/martymcmodding/qUINT) by Marty McFly (Pascal Gilcher) · [Depth3D](https://github.com/BlueSkyDefender/Depth3D) by BlueSkyDefender · [Azen](https://github.com/Zenteon/Azen) by Zenteon

I recommend these effects for what they do. Each author speaks for their own development process.

## Choose your shader

| | Build | Best for |
| :--- | :--- | :--- |
| **Flagship** | [Cracked Crystal](#cracked-crystal) | Richer indirect illumination and reflected light |
| **New · provisional** | [Luminal Ray AO](#luminal-ray-ao) | Direction-aware shadows and clay maquette studies |
| **Fixed baseline** | [Stable 1.4](#stable-14) | The established Twin Lanterns implementation |

### Cracked Crystal

The signature Lunar Flower lighting effect. Cracked Crystal gathers visible scene light and redistributes it over compatible surfaces to create bounded indirect illumination without replacing the original image. The default starts with the author's preferred preset 04.

**[Download Cracked Crystal](https://raw.githubusercontent.com/alia-june/Lunar-Flower/main/downloads/Twin-Lantern-Cracked-Crystal.zip)** · [Installation and controls](Twin-Lanterns/Cracked-Crystal/README.md) · [Checksum](downloads/Twin-Lantern-Cracked-Crystal.zip.sha256)

### Luminal Ray AO

A provisional **first-pass directional obscurance shader and illumination diagnostic instrument**. A single adaptive ray observes apparent illumination and determines the highlight-to-shadow fade. Rather than adding bounce light, Luminal Ray AO couples the direction and strength of shading to visible illumination.

**[Download Luminal Ray AO v0.3.3](https://raw.githubusercontent.com/alia-june/Lunar-Flower/ee3375941b785930ae57eb43b7f0899d28e574fa/downloads/provisional/Luminal-Ray-AO-v0.3.3-provisional.zip)** · [Installation and controls](https://github.com/alia-june/Lunar-Flower/blob/ee3375941b785930ae57eb43b7f0899d28e574fa/Twin-Lanterns/Luminal-Ray-AO/README.md) · [Checksum](https://github.com/alia-june/Lunar-Flower/blob/ee3375941b785930ae57eb43b7f0899d28e574fa/downloads/provisional/Luminal-Ray-AO-v0.3.3-provisional.zip.sha256)

- **One-ray concordance:** an optional guided detail correction derived from the same observed ray, with independently adjustable application gain. No secondary ray or bounce.
- **Guided feathering:** smooths the concordance correction according to nearby depth, illumination and ray-direction agreement, without blurring the primary ray shading.
- **Scene Aware:** protects relative shadows and highlights in games with existing tonal shading.
- **Diagnostics and Clay Maquette:** examine ray evidence, angular agreement, concordance, feathering and form.

Start with the included `Luminal-Ray-AO-Concordance.ini` for the new refinement, or `Luminal-Ray-AO-Reference.ini` for primary-only shading. Concordance and Scene Aware are opt-in; Overall Strength starts at 30%. The feathered correction adds at most 12 texture reads per admitted receiver, with no added render pass or render target.

[One-ray concordance and feathering guide](https://github.com/alia-june/Lunar-Flower/blob/ee3375941b785930ae57eb43b7f0899d28e574fa/Twin-Lanterns/Luminal-Ray-AO/ONE-RAY-CONCORDANCE.md) · [Scene Aware guide](https://github.com/alia-june/Lunar-Flower/blob/ee3375941b785930ae57eb43b7f0899d28e574fa/Twin-Lanterns/Luminal-Ray-AO/SCENE-AWARE.md) · [Publication record](https://github.com/alia-june/Lunar-Flower/blob/ee3375941b785930ae57eb43b7f0899d28e574fa/Twin-Lanterns/Luminal-Ray-AO/PUBLICATION.json) · [Development branch](https://github.com/alia-june/Lunar-Flower/tree/experiment/luminal-ray-ao-v0.3.3) · [v0.2.9 rollback](https://github.com/alia-june/Lunar-Flower/tree/experiment/luminal-ray-ao-v0.2.9)

*Provisional public research prototype, not a production promotion. Extracted CPU/static validation: 412,825 assertions; 70 detected mutations; 34,200 exact inherited host records with feathering disabled. Native compilation and GPU timing have not been independently verified; in-game visual feedback is positive but not a measured benchmark.*

### Stable 1.4

The established Twin Lanterns baseline, with half-resolution light gathering, surface-guided reconstruction and depth-aware upsampling. Includes optional Edge Ink and Edge Fill, and preserves the original Camera Obscura identifiers and configuration.

**[Download Stable 1.4](https://raw.githubusercontent.com/alia-june/Lunar-Flower/main/downloads/Twin-Lanterns-Stable-1.4-Input-Stability.zip)** · [Installation and controls](Twin-Lanterns/Stable-1.4/README.md) · [Checksum](downloads/Twin-Lanterns-Stable-1.4-Input-Stability.zip.sha256)

## Gallery

[![Elden Ring with Lazara and Twin Lanterns](Twin-Lanterns/assets/twin-lanterns-gallery-04.png)](Twin-Lanterns/README.md#gallery)

*Earlier Elden Ring capture with Lazara and Twin Lanterns; not a Luminal Ray AO comparison.*

[More screenshots and comparison frames](Twin-Lanterns/README.md#visual-comparison)

## Installation

1. Download one of the ZIPs above and extract it outside the shader search path.
2. Merge its `reshade-shaders` folder into your game's existing ReShade installation. Keep your installed `ReShade.fxh`, and replace an older copy of the same module instead of duplicating it.
3. Reload ReShade, enable the chosen technique, and select the included preset where provided. Preserve the game's working depth configuration.
4. Test one lighting effect at a time before combining effects.

Read the selected build's installation guide for its exact technique name, controls and diagnostic views.

## More from Lunar Flower

- [All downloads](downloads/README.md) — earlier builds, alternative labs, the full input-stability collection, OSCO and Fog Guard.
- [Twin Lanterns family](Twin-Lanterns/README.md) — architecture and evolution.
- [Lazara](https://github.com/dastardlyrat/Lazara-Reshade-Revival-Package) — complementary color work.
- [Fog Guard](development/fog-guard-v2/README.md) — atmospheric integration.

## Research and documentation

[Public shader API](Twin-Lanterns/API/0.1.0/) · [Frame input stability](Twin-Lanterns/FRAME_INPUT_STABILITY.md) · [Fog- and light-aware shading](docs/FOG_AND_LIGHT_AWARE_SHADING.md) · [Development Mill](development/mill/README.md) · [Theory index](theory/README.md) · [Research catalog](https://alia-june.github.io/research.html)

These shaders work with current-frame screen-space color and depth. They cannot recover hidden or off-screen geometry or guarantee compatibility with every game. Native compilation, visual quality and performance depend on the game and ReShade configuration. Detailed evidence and limitations accompany each build.

## License and authorship

[MIT License](LICENSE) · Project direction and authorship: **alia june**. Development, documentation and validation tooling were prepared with AI assistance under the author's direction. Third-party game imagery is outside the MIT software grant.

[Research ethics and programming doctrine](https://github.com/alia-june/ethical-and-intellectual-theory) · [Machine-readable research index](https://alia-june.github.io/research-index.json)
