#ifndef CAMERA_OBSCURA_FRAME_INPUT_FXH
#define CAMERA_OBSCURA_FRAME_INPUT_FXH

// SPDX-License-Identifier: MIT

// Fresh same-invocation inputs; no temporal reuse or back-buffer feedback.
// Capture precision is deliberate: keep float32 color and raw depth.
texture2D LFInput_FullResolutionDualRayAlphaColorTex { Width = BUFFER_WIDTH; Height = BUFFER_HEIGHT; Format = RGBA32F; MipLevels = 1; };
texture2D LFInput_FullResolutionDualRayAlphaDepthTex { Width = BUFFER_WIDTH; Height = BUFFER_HEIGHT; Format = RG32F; MipLevels = 1; };
sampler2D CAMERA_OBSCURA_FrameColorSampler { Texture = LFInput_FullResolutionDualRayAlphaColorTex; AddressU = CLAMP; AddressV = CLAMP; MinFilter = LINEAR; MagFilter = LINEAR; MipFilter = POINT; };
sampler2D CAMERA_OBSCURA_FrameDepthSampler { Texture = LFInput_FullResolutionDualRayAlphaDepthTex; AddressU = CLAMP; AddressV = CLAMP; MinFilter = LINEAR; MagFilter = LINEAR; MipFilter = POINT; };
// Only the capture shader is allowed to read these external inputs.
sampler2D FrameInputLiveColor { Texture = ReShade::BackBufferTex; MinFilter = POINT; MagFilter = POINT; MipFilter = POINT; AddressU = CLAMP; AddressV = CLAMP; };
sampler2D FrameInputLiveDepth { Texture = ReShade::DepthBufferTex; MinFilter = POINT; MagFilter = POINT; MipFilter = POINT; AddressU = CLAMP; AddressV = CLAMP; };
uniform bool FrameInputHasDepth < source = "bufready_depth"; >;
bool FrameInputRawValid(float rawDepth)
{
    // Ordered comparisons reject NaN, infinity and the invalid sentinel.
    return rawDepth >= 0.0 && rawDepth <= 1.0;
}
void FrameInputCapturePS(float4 position : SV_Position, float2 uv : TEXCOORD,
    out float4 colorOut : SV_Target0, out float2 depthOut : SV_Target1)
{
    colorOut = tex2Dlod(FrameInputLiveColor, float4(uv, 0.0, 0.0));
    float rawDepth = -1.0;
    if (FrameInputHasDepth)
        rawDepth = tex2Dlod(FrameInputLiveDepth, float4(uv, 0.0, 0.0)).r;
    bool valid = FrameInputHasDepth && FrameInputRawValid(rawDepth);
    depthOut = float2(valid ? rawDepth : -1.0, valid ? 1.0 : 0.0);
}
// Depth transform/linearization adapted from ReShade.fxh (CC0-1.0),
// https://github.com/crosire/reshade-shaders/blob/slim/Shaders/ReShade.fxh
// ReShade helper portion: SPDX-License-Identifier: CC0-1.0.
// Only the sample source and invalid-input gate differ from that helper.
float CAMERA_OBSCURA_FrameDepth(float2 texcoord)
	{
#if RESHADE_DEPTH_INPUT_IS_UPSIDE_DOWN
		texcoord.y = 1.0 - texcoord.y;
#endif
#if RESHADE_DEPTH_INPUT_IS_MIRRORED
                texcoord.x = 1.0 - texcoord.x;
#endif
		texcoord.x /= RESHADE_DEPTH_INPUT_X_SCALE;
		texcoord.y /= RESHADE_DEPTH_INPUT_Y_SCALE;
#if RESHADE_DEPTH_INPUT_X_PIXEL_OFFSET
		texcoord.x -= RESHADE_DEPTH_INPUT_X_PIXEL_OFFSET * BUFFER_RCP_WIDTH;
#else // Do not check RESHADE_DEPTH_INPUT_X_OFFSET, since it may be a decimal number, which the preprocessor cannot handle
		texcoord.x -= RESHADE_DEPTH_INPUT_X_OFFSET / 2.000000001;
#endif
#if RESHADE_DEPTH_INPUT_Y_PIXEL_OFFSET
		texcoord.y += RESHADE_DEPTH_INPUT_Y_PIXEL_OFFSET * BUFFER_RCP_HEIGHT;
#else
		texcoord.y += RESHADE_DEPTH_INPUT_Y_OFFSET / 2.000000001;
#endif
		float2 encoded = tex2Dlod(CAMERA_OBSCURA_FrameDepthSampler, float4(texcoord, 0, 0)).rg;
        if (!(encoded.y >= 0.999999 && FrameInputRawValid(encoded.x)))
            return 0.0;
        float depth = encoded.x * RESHADE_DEPTH_MULTIPLIER;

#if RESHADE_DEPTH_INPUT_IS_LOGARITHMIC
		const float C = 0.01;
		depth = (exp(depth * log(C + 1.0)) - 1.0) / C;
#endif
#if RESHADE_DEPTH_INPUT_IS_REVERSED
		depth = 1.0 - depth;
#endif
		const float N = 1.0;
		depth /= RESHADE_DEPTH_LINEARIZATION_FAR_PLANE - depth * (RESHADE_DEPTH_LINEARIZATION_FAR_PLANE - N);

		return depth;
	}

#endif
