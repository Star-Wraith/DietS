#pragma once

#include <Windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include "ColorShader.h"

/**
 * Renderer 클래스
 *
 * DirectX 11 기반 그래픽 렌더링 시스템을 관리한다.
 *
 * 주요 역할
 * - DirectX Device 및 DeviceContext 생성
 * - SwapChain 및 RenderTargetView 관리
 * - Viewport 및 화면 크기 변경 처리
 * - 그래픽 리소스 및 셰이더 초기화
 * - 프레임 렌더링 및 화면 출력
 */
class Renderer
{
public:
    Renderer() = default;
    ~Renderer() = default;

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // DirectX 11 초기화
    HRESULT Initialize(HWND hWnd);

    // 프레임 렌더링 시작
    void BeginFrame();

    // 테스트 삼각형 렌더링
    void DrawTriangle();

    // 프레임 렌더링 종료
    HRESULT EndFrame();

    // 윈도우 크기 변경 대응
    HRESULT Resize(UINT width, UINT height);

private:
    // Device 및 DeviceContext 생성
    HRESULT CreateDevice();

    // SwapChain 생성
    HRESULT CreateSwapChain(HWND hWnd);

    // 렌더링 대상 생성
    HRESULT CreateRenderTarget();

    // 테스트 삼각형 정점 버퍼 생성
    HRESULT CreateTriangleBuffer();

private:
    // 그래픽 리소스 생성
    Microsoft::WRL::ComPtr<ID3D11Device> device;

    // 그래픽 렌더링 명령 관리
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

    // 기본 색상 셰이더
    ColorShader colorShader;

    // 테스트 삼각형 정점 버퍼
    Microsoft::WRL::ComPtr<ID3D11Buffer>
        triangleVertexBuffer;
};