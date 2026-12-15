/**
 * Color Pixel Shader
 *
 * UV 좌표에 대응하는 텍스처 색상을 읽고
 * 전달받은 정점 색상을 곱하여 최종 색상을 출력한다.
 */

// 사용할 텍스처
Texture2D MainTexture : register(t0);

// 텍스처 샘플러
SamplerState MainSampler : register(s0);

// 픽셀 셰이더 입력
struct FPixelInput
{
    float4 Position : SV_POSITION;
    float4 Color : COLOR;
    float2 UV : TEXCOORD0;
};

// 픽셀 셰이더 진입점
float4 main(FPixelInput Input) : SV_TARGET
{
    // UV 좌표에 해당하는 텍스처 색상 획득
    float4 TextureColor = MainTexture.Sample(
        MainSampler,
        Input.UV
    );

    // 텍스처 색상과 정점 색상 결합
    return TextureColor * Input.Color;
}