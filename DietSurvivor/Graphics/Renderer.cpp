#include "Renderer.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

using Microsoft::WRL::ComPtr;

// DirectX 전체 초기화
HRESULT Renderer::Initialize(HWND hWnd)
{
    // 1. Device 생성
    HRESULT hr = CreateDevice();

    if (FAILED(hr))
    {
        return hr;
    }

    // 2. SwapChain 생성
    hr = CreateSwapChain(hWnd);

    if (FAILED(hr))
    {
        return hr;
    }

    // 3. 렌더링 대상 생성
    hr = CreateRenderTarget();

    if (FAILED(hr))
    {
        return hr;
    }

    // 4. 기본 색상 셰이더 초기화
    hr = colorShader.Initialize(device.Get());

    if (FAILED(hr))
    {
        return hr;
    }

    // 5. 삼각형 정점 버퍼 생성
    hr = CreateTriangleBuffer();

    if (FAILED(hr))
    {
        return hr;
    }

    return S_OK;
}

// Device 및 DeviceContext 생성
HRESULT Renderer::CreateDevice()
{
    const D3D_FEATURE_LEVEL featureLevels[] =
    {
        D3D_FEATURE_LEVEL_11_0
    };

    D3D_FEATURE_LEVEL selectedFeatureLevel = {};

    HRESULT hr = D3D11CreateDevice(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        0,
        featureLevels,
        ARRAYSIZE(featureLevels),
        D3D11_SDK_VERSION,
        device.GetAddressOf(),
        &selectedFeatureLevel,
        deviceContext.GetAddressOf()
    );

    return hr;
}

// SwapChain 생성
HRESULT Renderer::CreateSwapChain(HWND hWnd)
{
    ComPtr<IDXGIDevice> dxgiDevice;

    HRESULT hr = device.As(&dxgiDevice);

    if (FAILED(hr))
    {
        return hr;
    }

    ComPtr<IDXGIAdapter> adapter;

    hr = dxgiDevice->GetAdapter(
        adapter.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return hr;
    }

    ComPtr<IDXGIFactory2> factory;

    hr = adapter->GetParent(
        IID_PPV_ARGS(factory.GetAddressOf())
    );

    if (FAILED(hr))
    {
        return hr;
    }

    DXGI_SWAP_CHAIN_DESC1 desc = {};

    desc.Width = 0;
    desc.Height = 0;

    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;

    desc.SampleDesc.Count = 1;
    desc.SampleDesc.Quality = 0;

    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 2;

    desc.Scaling = DXGI_SCALING_STRETCH;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    desc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;

    hr = factory->CreateSwapChainForHwnd(
        device.Get(),
        hWnd,
        &desc,
        nullptr,
        nullptr,
        swapChain.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return hr;
    }

    // Alt + Enter에 의한 자동 전체 화면 전환 방지
    return factory->MakeWindowAssociation(
        hWnd,
        DXGI_MWA_NO_ALT_ENTER
    );
}

// 렌더링 대상 생성
HRESULT Renderer::CreateRenderTarget()
{
    ComPtr<ID3D11Texture2D> backBuffer;

    HRESULT hr = swapChain->GetBuffer(
        0,
        IID_PPV_ARGS(backBuffer.GetAddressOf())
    );

    if (FAILED(hr))
    {
        return hr;
    }

    hr = device->CreateRenderTargetView(
        backBuffer.Get(),
        nullptr,
        renderTargetView.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return hr;
    }

    // 실제 BackBuffer 크기 확인
    D3D11_TEXTURE2D_DESC bufferDesc = {};

    backBuffer->GetDesc(&bufferDesc);

    // Viewport 설정
    viewport.TopLeftX = 0.0f;
    viewport.TopLeftY = 0.0f;

    viewport.Width =
        static_cast<float>(bufferDesc.Width);

    viewport.Height =
        static_cast<float>(bufferDesc.Height);

    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;

    return S_OK;
}

// 프레임 렌더링 시작
void Renderer::BeginFrame()
{
    // 렌더링 대상 설정
    deviceContext->OMSetRenderTargets(
        1,
        renderTargetView.GetAddressOf(),
        nullptr
    );

    // 렌더링 영역 설정
    deviceContext->RSSetViewports(
        1,
        &viewport
    );

    // 배경색 설정 (RGBA)
    constexpr float clearColor[4] =
    {
        0.10f,
        0.20f,
        0.35f,
        1.00f
    };

    // 배경색으로 초기화
    deviceContext->ClearRenderTargetView(
        renderTargetView.Get(),
        clearColor
    );
}

// 프레임 렌더링 종료 및 화면 출력
HRESULT Renderer::EndFrame()
{
    return swapChain->Present(1, 0);
}

// 윈도우 크기 변경 처리
HRESULT Renderer::Resize(UINT width, UINT height)
{
    if (width == 0 || height == 0)
    {
        return S_OK;
    }

    // 크기가 동일하다면 재생성하지 않는다.
    if (viewport.Width == static_cast<float>(width) &&
        viewport.Height == static_cast<float>(height))
    {
        return S_OK;
    }

    // 기존 렌더링 대상 연결 해제
    deviceContext->OMSetRenderTargets(
        0,
        nullptr,
        nullptr
    );

    // 기존 RTV 참조 해제
    renderTargetView.Reset();

    // BackBuffer 크기 변경
    HRESULT hr = swapChain->ResizeBuffers(
        0,
        width,
        height,
        DXGI_FORMAT_UNKNOWN,
        0
    );

    if (FAILED(hr))
    {
        return hr;
    }

    // 새로운 BackBuffer에 맞춰 RTV 재생성
    return CreateRenderTarget();
}


// 테스트 삼각형 정점 버퍼 생성
HRESULT Renderer::CreateTriangleBuffer()
{
    // 삼각형을 구성하는 정점 3개
    const ColorVertex vertices[] =
    {
        // 위쪽 정점 - 빨간색
        {
            { 0.0f, 0.5f, 0.0f },
            { 1.0f, 0.0f, 0.0f, 1.0f }
        },

        // 오른쪽 아래 정점 - 초록색
        {
            { 0.5f, -0.5f, 0.0f },
            { 0.0f, 1.0f, 0.0f, 1.0f }
        },

        // 왼쪽 아래 정점 - 파란색
        {
            { -0.5f, -0.5f, 0.0f },
            { 0.0f, 0.0f, 1.0f, 1.0f }
        }
    };

    // 정점 버퍼 설정
    D3D11_BUFFER_DESC bufferDesc = {};

    // 생성 이후 데이터 변경 없음
    bufferDesc.Usage = D3D11_USAGE_IMMUTABLE;

    // 정점 데이터 전체 크기
    bufferDesc.ByteWidth =
        static_cast<UINT>(sizeof(vertices));

    // 정점 버퍼로 사용
    bufferDesc.BindFlags =
        D3D11_BIND_VERTEX_BUFFER;

    // CPU 직접 접근 불필요
    bufferDesc.CPUAccessFlags = 0;

    // 초기 정점 데이터 설정
    D3D11_SUBRESOURCE_DATA initialData = {};

    initialData.pSysMem = vertices;

    // GPU에서 사용할 정점 버퍼 생성
    HRESULT hr = device->CreateBuffer(
        &bufferDesc,
        &initialData,
        triangleVertexBuffer.GetAddressOf()
    );

    return hr;
}


// 테스트 삼각형 렌더링
void Renderer::DrawTriangle()
{
    // 셰이더 및 Input Layout 연결
    colorShader.Bind(deviceContext.Get());

    // 정점 하나의 바이트 크기
    const UINT stride = sizeof(ColorVertex);

    // 버퍼 시작 위치
    const UINT offset = 0;

    // 정점 버퍼 연결
    deviceContext->IASetVertexBuffers(
        0,
        1,
        triangleVertexBuffer.GetAddressOf(),
        &stride,
        &offset
    );

    // 정점 3개를 하나의 삼각형으로 구성
    deviceContext->IASetPrimitiveTopology(
        D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST
    );

    // 정점 3개를 사용하여 렌더링
    deviceContext->Draw(3, 0);
}