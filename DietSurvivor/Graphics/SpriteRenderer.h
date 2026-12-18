#pragma once

#include <d3d11.h>
#include <wrl/client.h>
#include <DirectXMath.h>

#include "ColorShader.h"
#include "Texture.h"
#include "SpriteAtlas.h"

/**
 * FSpriteConstantBuffer 구조체
 *
 * CPU에서 계산한 스프라이트 변환 행렬과 아틀라스 영역을
 * GPU의 Vertex Shader에 전달하기 위한 구조체.
 */
struct alignas(16) FSpriteConstantBuffer
{
    // 최종 변환 행렬
    DirectX::XMFLOAT4X4 Transform;

    // ColorVS의 UVRect와 같은 순서로 시작 U, 시작 V, 너비, 높이를 보낸다.
    DirectX::XMFLOAT4 UVRect;

    // HLSL 상수 버퍼의 16바이트 정렬을 유지한다. x는 피격 시 흰색을 섞을 비율이다.
    DirectX::XMFLOAT4 Effects;
};

// Constant Buffer 크기 검증
static_assert(
    sizeof(FSpriteConstantBuffer) % 16 == 0,
    "Constant Buffer size must be a multiple of 16."
    );

/**
 * SpriteRenderer 클래스
 *
 * DirectX 11을 이용하여 2D 이미지를
 * 원하는 위치와 크기, 회전으로 렌더링한다.
 *
 * 주요 역할
 * - 공용 사각형 메시 생성 및 관리
 * - 셰이더 및 입력 레이아웃 관리
 * - 샘플러 및 알파 블렌딩 관리
 * - 직교 투영 행렬 생성
 * - Constant Buffer를 통한 위치 및 크기 전달
 * - 텍스처 기반 스프라이트 렌더링
 */
class SpriteRenderer
{
public:
    SpriteRenderer() = default;
    ~SpriteRenderer() = default;

    // 복사 방지
    SpriteRenderer(const SpriteRenderer&) = delete;

    SpriteRenderer& operator=(
        const SpriteRenderer&
        ) = delete;

    // 스프라이트 렌더링 시스템 초기화
    HRESULT Initialize(
        ID3D11Device* InDevice,
        ID3D11DeviceContext* InDeviceContext
    );

    // 한 프레임의 스프라이트 렌더링 준비
    void Begin(
        float ScreenWidth,
        float ScreenHeight
    );

    // 스프라이트 렌더링
    // X, Y는 이미지의 중심 좌표
    // Rotation은 라디안 단위
    void Draw(
        const Texture& InTexture,
        ESprite Sprite,
        float X,
        float Y,
        float Width,
        float Height,
        float Rotation = 0.0f,
        bool bFlipX = false,
        float HitFlash = 0.0f
    );

private:
    // 공용 사각형 버퍼 생성
    HRESULT CreateQuadBuffers();

    // 변환 행렬 전달용 Constant Buffer 생성
    HRESULT CreateConstantBuffer();

    // 텍스처 샘플러 생성
    HRESULT CreateSamplerState();

    // 알파 블렌딩 상태 생성
    HRESULT CreateBlendState();

    // 그래픽 리소스 생성 인터페이스
    Microsoft::WRL::ComPtr<ID3D11Device>
        Device;

    // 그래픽 명령 인터페이스
    Microsoft::WRL::ComPtr<ID3D11DeviceContext>
        DeviceContext;

    // 스프라이트 렌더링 셰이더
    ColorShader SpriteShader;

    // 공용 정점 버퍼
    Microsoft::WRL::ComPtr<ID3D11Buffer>
        QuadVertexBuffer;

    // 공용 인덱스 버퍼
    Microsoft::WRL::ComPtr<ID3D11Buffer>
        QuadIndexBuffer;

    // 변환 행렬 전달용 버퍼
    Microsoft::WRL::ComPtr<ID3D11Buffer>
        ConstantBuffer;

    // 텍스처 필터링 상태
    Microsoft::WRL::ComPtr<ID3D11SamplerState>
        SamplerState;

    // 알파 블렌딩 상태
    Microsoft::WRL::ComPtr<ID3D11BlendState>
        BlendState;

    // 인덱스 개수
    UINT QuadIndexCount = 0;

    // 화면 크기에 대응하는 직교 투영 행렬
    DirectX::XMFLOAT4X4 Projection = {};
};
