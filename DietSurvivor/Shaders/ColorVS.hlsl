/**
 * Color Vertex Shader
 *
 * 정점의 위치, 색상, UV 좌표를 입력받아
 * 다음 그래픽스 파이프라인 단계에 전달한다.
 */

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

    // 클립 공간 위치 전달
    output.position = float4(
        input.position,
        1.0f
    );

    // 정점 색상 전달
    output.color = input.color;

    // 텍스처 좌표 전달
    output.uv = input.uv;

    return output;
}