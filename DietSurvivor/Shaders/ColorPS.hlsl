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

/**
 * FPixelInput 구조체
 *
 * 래스터화 후 픽셀 셰이더가 받는 화면 위치, 색상과 UV다.
 * UV로 텍스처에서 색상을 읽고 보간된 정점 색상을 곱해 최종 색상을 구한다.
 */
struct FPixelInput
{
    float4 Position : SV_POSITION;
    float4 Color : COLOR;
    float2 UV : TEXCOORD0;
    float HitFlash : TEXCOORD1;
};

// 픽셀 셰이더 진입점
float4 main(FPixelInput Input) : SV_TARGET
{
    // UV 좌표에 해당하는 텍스처 색상 획득
    float4 TextureColor = MainTexture.Sample(
        MainSampler,
        Input.UV
    );

    // 알파가 미리 곱해진 텍스처이므로 흰색도 알파만큼만 더한다.
    // 투명 픽셀의 RGB는 0으로 유지되어 사각형 테두리가 나타나지 않는다.
    TextureColor.rgb = lerp(TextureColor.rgb, TextureColor.aaa, saturate(Input.HitFlash));

    return TextureColor * Input.Color;
}