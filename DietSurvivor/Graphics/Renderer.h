#pragma once

#include <Windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

/**
 * Renderer 클래스
 *
 * DirectX 11의 기본 그래픽 장치와
 * 화면 출력에 필요한 리소스를 관리한다.
 *
 * 주요 역할
 * - Device 및 DeviceContext 생성
 * - SwapChain 및 RenderTargetView 관리
 * - Viewport 설정
 * - 프레임 시작 및 종료
 * - 윈도우 크기 변경 처리
 */
class Renderer
{
public:
    Renderer() = default;
    ~Renderer() = default;

    // 복사 방지
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // DirectX 초기화
    HRESULT Initialize(HWND WindowHandle);

    // 렌더링 시작
    void BeginFrame();

    // 렌더링 종료
    HRESULT EndFrame();

    // 윈도우 크기 변경
    HRESULT Resize(UINT Width, UINT Height);

    // 그래픽 장치 반환
    ID3D11Device* GetDevice() const
    {
        return Device.Get();
    }

    // 그래픽 렌더링 명령 인터페이스 반환
    ID3D11DeviceContext* GetDeviceContext() const
    {
        return DeviceContext.Get();
    }

    // 현재 렌더링 영역의 가로 크기
    float GetWidth() const
    {
        return Viewport.Width;
    }

    // 현재 렌더링 영역의 세로 크기
    float GetHeight() const
    {
        return Viewport.Height;
    }

private:
    // 그래픽 장치 생성
    HRESULT CreateDevice();

    // SwapChain 생성
    HRESULT CreateSwapChain(HWND WindowHandle);

    // 렌더링 대상 생성
    HRESULT CreateRenderTarget();

private:
    // 그래픽 리소스 생성
    Microsoft::WRL::ComPtr<ID3D11Device>
        Device;

    // 렌더링 명령 관리
    Microsoft::WRL::ComPtr<ID3D11DeviceContext>
        DeviceContext;

    // 화면 출력 버퍼 관리
    Microsoft::WRL::ComPtr<IDXGISwapChain1>
        SwapChain;

    // 렌더링 대상
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView>
        RenderTargetView;

    // 렌더링 영역
    D3D11_VIEWPORT Viewport = {};
};