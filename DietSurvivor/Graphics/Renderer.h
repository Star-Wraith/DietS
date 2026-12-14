#pragma once

#include <Windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include "ColorShader.h"
#include "Texture.h"

/**
 * Renderer 클래스
 *
 * DirectX 11 기반 그래픽 렌더링 시스템을 관리한다.
 *
 * 주요 역할
 * - DirectX Device 및 DeviceContext 생성
 * - SwapChain 및 RenderTargetView 관리
 * - Vertex Buffer 및 Index Buffer 관리
 * - 텍스처와 샘플러 상태 관리
 * - 알파 블렌딩 및 프레임 출력
 */
class Renderer
{
public:
    Renderer() = default;
    ~Renderer() = default;

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // DirectX 초기화
    HRESULT Initialize(HWND hWnd);

    // 렌더링 시작
    void BeginFrame();

    // 텍스처가 적용된 사각형 렌더링
    void DrawQuad();

    // 렌더링 종료
    HRESULT EndFrame();

    // 화면 크기 변경
    HRESULT Resize(UINT width, UINT height);

private:
    // Device 생성
    HRESULT CreateDevice();

    // SwapChain 생성
    HRESULT CreateSwapChain(HWND hWnd);

    // 렌더링 대상 생성
    HRESULT CreateRenderTarget();

    // 사각형 버퍼 생성
    HRESULT CreateQuadBuffers();

    // 테스트 텍스처 로딩
    HRESULT LoadTestTexture();

    // 텍스처 샘플러 생성
    HRESULT CreateSamplerState();

    // 알파 블렌딩 상태 생성
    HRESULT CreateBlendState();

private:
    // 그래픽 리소스 생성
    Microsoft::WRL::ComPtr<ID3D11Device>
        device;

    // 렌더링 명령 관리
    Microsoft::WRL::ComPtr<ID3D11DeviceContext>
        deviceContext;

    // 화면 출력 버퍼 관리
    Microsoft::WRL::ComPtr<IDXGISwapChain1>
        swapChain;

    // 렌더링 대상
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView>
        renderTargetView;

    // 렌더링 영역
    D3D11_VIEWPORT viewport = {};

    // 기본 셰이더
    ColorShader colorShader;

    // 사각형 정점 버퍼
    Microsoft::WRL::ComPtr<ID3D11Buffer>
        quadVertexBuffer;

    // 사각형 인덱스 버퍼
    Microsoft::WRL::ComPtr<ID3D11Buffer>
        quadIndexBuffer;

    // 인덱스 개수
    UINT quadIndexCount = 0;

    // 테스트 이미지 텍스처
    Texture testTexture;

    // 텍스처 필터링 및 주소 처리
    Microsoft::WRL::ComPtr<ID3D11SamplerState>
        samplerState;

    // 투명도 혼합 처리
    Microsoft::WRL::ComPtr<ID3D11BlendState>
        blendState;
};