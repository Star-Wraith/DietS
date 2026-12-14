/**
 * Color Pixel Shader
 *
 * 래스터라이저를 통해 보간된 색상 정보를 입력받아
 * 렌더 타깃에 기록할 색상을 반환한다.
 */

// 픽셀 셰이더 입력 구조체
struct PS_INPUT
{
    float4 position : SV_POSITION;
    float4 color : COLOR;
};

// 픽셀 셰이더 진입점
float4 main(PS_INPUT input) : SV_TARGET
{
    return input.color;
}