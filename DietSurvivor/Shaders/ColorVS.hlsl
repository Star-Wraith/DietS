/**
 * Color Vertex Shader
 *
 * 정점의 위치와 색상 정보를 입력받아
 * 클립 공간 위치와 색상을 다음 단계로 전달한다.
 */

// 정점 셰이더 입력 구조체
struct VS_INPUT
{
    float3 position : POSITION;
    float4 color : COLOR;
};

// 정점 셰이더 출력 구조체
struct VS_OUTPUT
{
    float4 position : SV_POSITION;
    float4 color : COLOR;
};

// 정점 셰이더 진입점
VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;

    // 3차원 좌표를 동차 좌표로 변환
    output.position = float4(
        input.position,
        1.0f
    );

    // 정점 색상을 그대로 전달
    output.color = input.color;

    return output;
}