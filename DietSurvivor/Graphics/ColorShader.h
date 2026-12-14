#pragma once

#include <d3d11.h>
#include <wrl/client.h>
#include <DirectXMath.h>

/**
 * ColorVertex 구조체
 *
 * 정점 하나가 가지는 위치와 색상 정보를 저장한다.
 * HLSL의 VS_INPUT 구조체와 대응한다.
 */
struct ColorVertex
{
    // 정점 위치 (X, Y, Z)
    DirectX::XMFLOAT3 position;

    // 정점 색상 (R, G, B, A)
    DirectX::XMFLOAT4 color;
};

/**
 * ColorShader 클래스
 *
 * 정점 색상을 이용한 기본 렌더링 셰이더를 관리한다.
 *
 * 주요 역할
 * - 컴파일된 셰이더 파일 로드
 * - Vertex Shader 생성
 * - Pixel Shader 생성
 * - 정점 데이터에 대응하는 Input Layout 생성
 * - 그래픽스 파이프라인에 셰이더 연결
 */
class ColorShader
{
public:
    ColorShader() = default;
    ~ColorShader() = default;

    // 셰이더 객체 복사 방지
    ColorShader(const ColorShader&) = delete;
    ColorShader& operator=(const ColorShader&) = delete;

    // 셰이더 및 Input Layout 초기화
    HRESULT Initialize(ID3D11Device* device);

    // 그래픽스 파이프라인에 셰이더 연결
    void Bind(ID3D11DeviceContext* deviceContext) const;

private:
    // 정점 셰이더
    Microsoft::WRL::ComPtr<ID3D11VertexShader>
        vertexShader;

    // 픽셀 셰이더
    Microsoft::WRL::ComPtr<ID3D11PixelShader>
        pixelShader;

    // 정점 데이터의 메모리 구조 정의
    Microsoft::WRL::ComPtr<ID3D11InputLayout>
        inputLayout;
};