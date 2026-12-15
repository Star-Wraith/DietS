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
};

// 정점 셰이더 입력
struct FVertexInput
{
    float3 Position : POSITION;
    float4 Color : COLOR;
    float2 UV : TEXCOORD0;
};

// 정점 셰이더 출력
struct FVertexOutput
{
    float4 Position : SV_POSITION;
    float4 Color : COLOR;
    float2 UV : TEXCOORD0;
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

    // 텍스처 좌표 전달
    Output.UV = Input.UV;

    return Output;
}