#pragma once

#include <d3d11.h>
#include <wrl/client.h>
#include <DirectXMath.h>

/**
 * FColorVertex 구조체
 *
 * 정점 하나의 위치, 색상, UV 좌표를 저장한다.
 * HLSL의 FVertexInput 구조체와 대응한다.
 */
struct FColorVertex
{
    // 정점 위치
    DirectX::XMFLOAT3 Position;

    // 정점 색상
    DirectX::XMFLOAT4 Color;

    // 텍스처 좌표
    DirectX::XMFLOAT2 UV;
};

/**
 * ColorShader 클래스
 *
 * 정점 위치, 색상 및 텍스처 좌표를 처리하는
 * 기본 렌더링 셰이더를 관리한다.
 *
 * 주요 역할
 * - 컴파일된 셰이더 파일 로드
 * - Vertex Shader 및 Pixel Shader 생성
 * - Input Layout 생성
 * - 그래픽스 파이프라인에 셰이더 연결
 */
class ColorShader
{
public:
    ColorShader() = default;
    ~ColorShader() = default;

    ColorShader(const ColorShader&) = delete;
    ColorShader& operator=(const ColorShader&) = delete;

    // 셰이더 초기화
    HRESULT Initialize(ID3D11Device* Device);

    // 셰이더 연결
    void Bind(
        ID3D11DeviceContext* DeviceContext
    ) const;

private:
    // 정점 셰이더
    Microsoft::WRL::ComPtr<ID3D11VertexShader>
        VertexShader;

    // 픽셀 셰이더
    Microsoft::WRL::ComPtr<ID3D11PixelShader>
        PixelShader;

    // 정점 데이터의 메모리 구성
    Microsoft::WRL::ComPtr<ID3D11InputLayout>
        InputLayout;
};