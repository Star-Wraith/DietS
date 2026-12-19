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

/// 입력 슬롯 1에서 스프라이트마다 한 번씩 전진한다. 변환 행렬의 네 행,
/// 아틀라스 영역, 피격 강도의 순서는 ColorVS와 맞춰야 한다.
struct FSpriteInstance
{
    DirectX::XMFLOAT4X4 Transform;
    DirectX::XMFLOAT4 UVRect;
    float HitFlash;
};

static_assert(sizeof(FSpriteInstance) == 84);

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