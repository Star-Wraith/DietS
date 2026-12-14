#pragma once

#include <Windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

class Renderer
{
public:
    Renderer() = default;
    ~Renderer() = default;

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // DirectX 11 초기화
    HRESULT Initialize(HWND hWnd);

    // 렌더링 시작
    void BeginFrame();

    // 렌더링 결과 출력
    HRESULT EndFrame();

    // 창 크기 변경 대응
    HRESULT Resize(UINT width, UINT height);

private:
    // Device 및 DeviceContext 생성
    HRESULT CreateDevice();

    // SwapChain 생성
    HRESULT CreateSwapChain(HWND hWnd);

    // BackBuffer를 이용한 RTV 생성
    HRESULT CreateRenderTarget();

private:
    // 그래픽 리소스 생성
    Microsoft::WRL::ComPtr<ID3D11Device> device;

    // 렌더링 명령 관리
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> deviceContext;

    // 화면 출력 버퍼 관리
    Microsoft::WRL::ComPtr<IDXGISwapChain1> swapChain;

    // 렌더링 대상
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> renderTargetView;

    // 렌더링 영역
    D3D11_VIEWPORT viewport = {};
};