/**
 * Color Vertex Shader
 *
 * 정점의 로컬 위치를 변환 행렬을 이용하여
 * 클립 공간 좌표로 변환한다.
 *
 * 정점 색상과 UV 좌표를 다음 단계로 전달한다.
 */

// CPU에서 전달받는 변환 행렬
cbuffer TransformBuffer : register(b0)
{
    row_major float4x4 Transform;
    float4 UVRect;  // xy는 한 칸의 시작 UV, zw는 전체에서 차지하는 비율
    float4 Effects;  // x는 피격 강조 강도
};

/**
 * FVertexInput 구조체
 *
 * 정점 버퍼에 저장한 FColorVertex 하나를 정점 셰이더가 입력으로 받는다.
 * POSITION, COLOR, TEXCOORD0은 입력 레이아웃의 각 항목과 대응한다.
 */
struct FVertexInput
{
    float3 Position : POSITION;
    float4 Color : COLOR;
    float2 UV : TEXCOORD0;
};

/**
 * FVertexOutput 구조체
 *
 * 정점 셰이더가 변환한 클립 공간 위치와 정점별 색상, UV를 전달한다.
 * 래스터화 과정에서 삼각형 내부의 각 픽셀에 맞게 색상과 UV가 보간된다.
 */
struct FVertexOutput
{
    float4 Position : SV_POSITION;
    float4 Color : COLOR;
    float2 UV : TEXCOORD0;
    float HitFlash : TEXCOORD1;
};

// 정점 셰이더 진입점
FVertexOutput main(FVertexInput Input)
{
    FVertexOutput Output;

    // 로컬 정점 좌표
    float4 LocalPosition = float4(
        Input.Position,
        1.0f
    );

    // 변환 행렬을 적용하여 클립 공간으로 이동
    Output.Position = mul(
        LocalPosition,
        Transform
    );

    // 정점 색상 전달
    Output.Color = Input.Color;
    Output.HitFlash = Effects.x;

    // 텍스처 좌표 전달
    Output.UV = UVRect.xy + Input.UV * UVRect.zw;

    return Output;
}