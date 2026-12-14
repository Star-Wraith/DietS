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
    row_major float4x4 transform;
};

// 정점 셰이더 입력
struct VS_INPUT
{
    float3 position : POSITION;
    float4 color : COLOR;
    float2 uv : TEXCOORD0;
};

// 정점 셰이더 출력
struct VS_OUTPUT
{
    float4 position : SV_POSITION;
    float4 color : COLOR;
    float2 uv : TEXCOORD0;
};

// 정점 셰이더 진입점
VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;

    // 로컬 정점 좌표
    float4 localPosition = float4(
        input.position,
        1.0f
    );

    // 변환 행렬을 적용하여 클립 공간으로 이동
    output.position = mul(
        localPosition,
        transform
    );

    // 정점 색상 전달
    output.color = input.color;

    // 텍스처 좌표 전달
    output.uv = input.uv;

    return output;
}