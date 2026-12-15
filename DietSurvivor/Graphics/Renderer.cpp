#include "Renderer.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

using Microsoft::WRL::ComPtr;

// DirectX 기본 그래픽 시스템 초기화
HRESULT Renderer::Initialize(HWND WindowHandle)
{
    // 그래픽 장치 생성
    HRESULT Result = CreateDevice();

    if (FAILED(Result))
    {
        return Result;
    }

    // SwapChain 생성
    Result = CreateSwapChain(WindowHandle);

    if (FAILED(Result))
    {
        return Result;
    }

    // 렌더링 대상 생성
    Result = CreateRenderTarget();

    if (FAILED(Result))
    {
        return Result;
    }

    return S_OK;
}

// Device 및 DeviceContext 생성
HRESULT Renderer::CreateDevice()
{
    const D3D_FEATURE_LEVEL FeatureLevels[] =
    {
        D3D_FEATURE_LEVEL_11_0
    };

    D3D_FEATURE_LEVEL SelectedFeatureLevel = {};

    HRESULT Result = D3D11CreateDevice(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        0,
        FeatureLevels,
        ARRAYSIZE(FeatureLevels),
        D3D11_SDK_VERSION,
        Device.GetAddressOf(),
        &SelectedFeatureLevel,
        DeviceContext.GetAddressOf()
    );

    return Result;
}

// SwapChain 생성
HRESULT Renderer::CreateSwapChain(HWND WindowHandle)
{
    ComPtr<IDXGIDevice> DXGIDevice;

    HRESULT Result = Device.As(&DXGIDevice);

    if (FAILED(Result))
    {
        return Result;
    }

    ComPtr<IDXGIAdapter> Adapter;

    Result = DXGIDevice->GetAdapter(
        Adapter.GetAddressOf()
    );

    if (FAILED(Result))
    {
        return Result;
    }

    ComPtr<IDXGIFactory2> Factory;

    Result = Adapter->GetParent(
        IID_PPV_ARGS(Factory.GetAddressOf())
    );

    if (FAILED(Result))
    {
        return Result;
    }

    DXGI_SWAP_CHAIN_DESC1 Desc = {};

    Desc.Width = 0;
    Desc.Height = 0;

    Desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;

    Desc.SampleDesc.Count = 1;
    Desc.SampleDesc.Quality = 0;

    Desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    Desc.BufferCount = 2;

    Desc.Scaling = DXGI_SCALING_STRETCH;
    Desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    Desc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;

    Result = Factory->CreateSwapChainForHwnd(
        Device.Get(),
        WindowHandle,
        &Desc,
        nullptr,
        nullptr,
        SwapChain.GetAddressOf()
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // Alt + Enter에 의한 자동 전체 화면 전환 방지
    return Factory->MakeWindowAssociation(
        WindowHandle,
        DXGI_MWA_NO_ALT_ENTER
    );
}

// 렌더링 대상 생성
HRESULT Renderer::CreateRenderTarget()
{
    ComPtr<ID3D11Texture2D> BackBuffer;

    HRESULT Result = SwapChain->GetBuffer(
        0,
        IID_PPV_ARGS(BackBuffer.GetAddressOf())
    );

    if (FAILED(Result))
    {
        return Result;
    }

    Result = Device->CreateRenderTargetView(
        BackBuffer.Get(),
        nullptr,
        RenderTargetView.GetAddressOf()
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // 실제 BackBuffer 크기 확인
    D3D11_TEXTURE2D_DESC BufferDesc = {};

    BackBuffer->GetDesc(&BufferDesc);

    // Viewport 설정
    Viewport.TopLeftX = 0.0f;
    Viewport.TopLeftY = 0.0f;

    Viewport.Width =
        static_cast<float>(BufferDesc.Width);

    Viewport.Height =
        static_cast<float>(BufferDesc.Height);

    Viewport.MinDepth = 0.0f;
    Viewport.MaxDepth = 1.0f;

    return S_OK;
}

// 프레임 렌더링 시작
void Renderer::BeginFrame()
{
    // 렌더링 대상 설정
    DeviceContext->OMSetRenderTargets(
        1,
        RenderTargetView.GetAddressOf(),
        nullptr
    );

    // 렌더링 영역 설정
    DeviceContext->RSSetViewports(
        1,
        &Viewport
    );

    // 배경색 설정 (RGBA)
    constexpr float ClearColor[4] =
    {
        0.10f,
        0.20f,
        0.35f,
        1.00f
    };

    // 배경색으로 초기화
    DeviceContext->ClearRenderTargetView(
        RenderTargetView.Get(),
        ClearColor
    );
}

// 프레임 렌더링 종료 및 화면 출력
HRESULT Renderer::EndFrame()
{
    return SwapChain->Present(1, 0);
}

// 윈도우 크기 변경 처리
HRESULT Renderer::Resize(UINT Width, UINT Height)
{
    if (Width == 0 || Height == 0)
    {
        return S_OK;
    }

    // 크기가 동일하다면 재생성하지 않는다.
    if (Viewport.Width == static_cast<float>(Width) &&
        Viewport.Height == static_cast<float>(Height))
    {
        return S_OK;
    }

    // 기존 렌더링 대상 연결 해제
    DeviceContext->OMSetRenderTargets(
        0,
        nullptr,
        nullptr
    );

    // 기존 RTV 참조 해제
    RenderTargetView.Reset();

    // BackBuffer 크기 변경
    HRESULT Result = SwapChain->ResizeBuffers(
        0,
        Width,
        Height,
        DXGI_FORMAT_UNKNOWN,
        0
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // 새로운 BackBuffer에 맞춰 RTV 재생성
    return CreateRenderTarget();
}

