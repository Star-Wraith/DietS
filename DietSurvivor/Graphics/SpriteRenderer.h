#pragma once

#include <d3d11.h>
#include <wrl/client.h>
#include <DirectXMath.h>

#include "ColorShader.h"
#include "Texture.h"
#include "SpriteAtlas.h"

#include <vector>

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
 * - 같은 아틀라스를 사용하는 연속 스프라이트의 인스턴스 일괄 전송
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

    // 마지막 묶음을 전송하고 버퍼 매핑 실패를 호출자에게 알린다.
    HRESULT End();

private:
    void Flush();
    // 공용 사각형 버퍼 생성
    HRESULT CreateQuadBuffers();

    // 공용 사각형과 별개로 매 프레임 바뀌는 인스턴스 전용 버퍼를 만든다.
    HRESULT CreateInstanceBuffer();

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

    // 적 1,000개와 적 탄환 256개 및 플레이어를 한 번에 그릴 수 있는 크기다.
    static constexpr UINT BatchCapacity = 2048;
    Microsoft::WRL::ComPtr<ID3D11Buffer> InstanceBuffer;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> BatchTexture;
    std::vector<FSpriteInstance> Instances;
    HRESULT BatchResult = S_OK;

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
