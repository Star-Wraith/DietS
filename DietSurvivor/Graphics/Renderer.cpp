#include "Renderer.h"

#include <cstdint>
#include <iterator>
#include <filesystem>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

using Microsoft::WRL::ComPtr;

// DirectX 전체 초기화
HRESULT Renderer::Initialize(HWND hWnd)
{
    HRESULT hr = CreateDevice();

    if (FAILED(hr))
    {
        return hr;
    }

    hr = CreateSwapChain(hWnd);

    if (FAILED(hr))
    {
        return hr;
    }

    hr = CreateRenderTarget();

    if (FAILED(hr))
    {
        return hr;
    }

    hr = colorShader.Initialize(device.Get());

    if (FAILED(hr))
    {
        return hr;
    }

    hr = CreateQuadBuffers();

    if (FAILED(hr))
    {
        return hr;
    }

    // 테스트 이미지 로드
    hr = LoadTestTexture();

    if (FAILED(hr))
    {
        return hr;
    }

    // 샘플러 생성
    hr = CreateSamplerState();

    if (FAILED(hr))
    {
        return hr;
    }

    // 알파 블렌딩 생성
    hr = CreateBlendState();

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


// 사각형 정점 버퍼 및 인덱스 버퍼 생성
HRESULT Renderer::CreateQuadBuffers()
{
    // ========================================
    // 1. 정점 데이터 정의
    // ========================================
   
    // 사각형 정점 데이터
    const ColorVertex vertices[] =
    {
        // V0 : 왼쪽 위
        {
            { -0.5f, 0.5f, 0.0f },
            { 1.0f, 1.0f, 1.0f, 1.0f },
            { 0.0f, 0.0f }
        },

        // V1 : 오른쪽 위
        {
            { 0.5f, 0.5f, 0.0f },
            { 1.0f, 1.0f, 1.0f, 1.0f },
            { 1.0f, 0.0f }
        },

        // V2 : 오른쪽 아래
        {
            { 0.5f, -0.5f, 0.0f },
            { 1.0f, 1.0f, 1.0f, 1.0f },
            { 1.0f, 1.0f }
        },

        // V3 : 왼쪽 아래
        {
            { -0.5f, -0.5f, 0.0f },
            { 1.0f, 1.0f, 1.0f, 1.0f },
            { 0.0f, 1.0f }
        }
    };

    // ========================================
    // 2. 정점 버퍼 생성
    // ========================================

    D3D11_BUFFER_DESC vertexBufferDesc = {};

    // 생성 이후 정점 데이터 변경 없음
    vertexBufferDesc.Usage =
        D3D11_USAGE_IMMUTABLE;

    // 정점 배열 전체 바이트 크기
    vertexBufferDesc.ByteWidth =
        static_cast<UINT>(sizeof(vertices));

    // 정점 버퍼 용도로 지정
    vertexBufferDesc.BindFlags =
        D3D11_BIND_VERTEX_BUFFER;

    // CPU 직접 접근 불필요
    vertexBufferDesc.CPUAccessFlags = 0;

    // 초기 정점 데이터 설정
    D3D11_SUBRESOURCE_DATA vertexData = {};

    vertexData.pSysMem = vertices;

    // 정점 버퍼 생성
    HRESULT hr = device->CreateBuffer(
        &vertexBufferDesc,
        &vertexData,
        quadVertexBuffer.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return hr;
    }

    // ========================================
    // 3. 인덱스 데이터 정의
    // ========================================

    const std::uint16_t indices[] =
    {
        0, 1, 2,  // 첫 번째 삼각형
        0, 2, 3   // 두 번째 삼각형
    };

    // 인덱스 개수 저장
    quadIndexCount = static_cast<UINT>(
        std::size(indices)
        );

    // ========================================
    // 4. 인덱스 버퍼 생성
    // ========================================

    D3D11_BUFFER_DESC indexBufferDesc = {};

    // 생성 이후 인덱스 데이터 변경 없음
    indexBufferDesc.Usage =
        D3D11_USAGE_IMMUTABLE;

    // 인덱스 배열 전체 바이트 크기
    indexBufferDesc.ByteWidth =
        static_cast<UINT>(sizeof(indices));

    // 인덱스 버퍼 용도로 지정
    indexBufferDesc.BindFlags =
        D3D11_BIND_INDEX_BUFFER;

    // CPU 직접 접근 불필요
    indexBufferDesc.CPUAccessFlags = 0;

    // 초기 인덱스 데이터 설정
    D3D11_SUBRESOURCE_DATA indexData = {};

    indexData.pSysMem = indices;

    // 인덱스 버퍼 생성
    hr = device->CreateBuffer(
        &indexBufferDesc,
        &indexData,
        quadIndexBuffer.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return hr;
    }

    return S_OK;
}

// 텍스처가 적용된 사각형 렌더링
void Renderer::DrawQuad()
{
    // 1. 셰이더 및 Input Layout 연결
    colorShader.Bind(deviceContext.Get());

    // 2. 정점 버퍼 설정
    const UINT stride = sizeof(ColorVertex);

    const UINT offset = 0;

    deviceContext->IASetVertexBuffers(
        0,
        1,
        quadVertexBuffer.GetAddressOf(),
        &stride,
        &offset
    );

    // 3. 인덱스 버퍼 연결
    deviceContext->IASetIndexBuffer(
        quadIndexBuffer.Get(),
        DXGI_FORMAT_R16_UINT,
        0
    );

    // 4. 도형 구성 방식 설정
    deviceContext->IASetPrimitiveTopology(
        D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST
    );

    // 5. 테스트 텍스처의 SRV 획득
    ID3D11ShaderResourceView* srv =
        testTexture.GetSRV();

    // 6. Pixel Shader의 t0 슬롯에 텍스처 연결
    deviceContext->PSSetShaderResources(
        0,
        1,
        &srv
    );

    // 7. Pixel Shader의 s0 슬롯에 샘플러 연결
    deviceContext->PSSetSamplers(
        0,
        1,
        samplerState.GetAddressOf()
    );

    // 8. 알파 블렌딩 연결
    deviceContext->OMSetBlendState(
        blendState.Get(),
        nullptr,
        0xFFFFFFFF
    );

    // 9. 인덱스 기반 사각형 렌더링
    deviceContext->DrawIndexed(
        quadIndexCount,
        0,
        0
    );
}

// 실행 파일 위치를 기준으로 테스트 이미지 로드
HRESULT Renderer::LoadTestTexture()
{
    // 실행 파일 경로 획득
    wchar_t executablePath[MAX_PATH] = {};

    const DWORD length = GetModuleFileNameW(
        nullptr,
        executablePath,
        MAX_PATH
    );

    if (length == 0)
    {
        return HRESULT_FROM_WIN32(
            GetLastError()
        );
    }

    if (length >= MAX_PATH)
    {
        return HRESULT_FROM_WIN32(
            ERROR_INSUFFICIENT_BUFFER
        );
    }

    // 실행 파일이 존재하는 디렉터리
    const std::filesystem::path directory =
        std::filesystem::path(executablePath)
        .parent_path();

    // 이미지 파일 경로 생성
    const auto texturePath =
        directory /
        L"Assets" /
        L"Textures" /
        L"Test.png";

    // 테스트 텍스처 생성
    return testTexture.LoadFromFile(
        device.Get(),
        texturePath.c_str()
    );
}

// 텍스처 샘플링 상태 생성
HRESULT Renderer::CreateSamplerState()
{
    D3D11_SAMPLER_DESC desc = {};

    // 이미지 확대 및 축소 시 선형 보간
    desc.Filter =
        D3D11_FILTER_MIN_MAG_MIP_LINEAR;

    // UV 좌표가 범위를 벗어나면 가장자리 유지
    desc.AddressU =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    desc.AddressV =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    desc.AddressW =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    // 비등방성 필터링 미사용
    desc.MaxAnisotropy = 1;

    // 깊이 비교 샘플링 미사용
    desc.ComparisonFunc =
        D3D11_COMPARISON_NEVER;

    // 사용할 Mipmap 범위
    desc.MinLOD = 0.0f;
    desc.MaxLOD = D3D11_FLOAT32_MAX;

    // 샘플러 생성
    return device->CreateSamplerState(
        &desc,
        samplerState.GetAddressOf()
    );
}

// PNG 투명도 처리를 위한 알파 블렌딩 생성
HRESULT Renderer::CreateBlendState()
{
    D3D11_BLEND_DESC desc = {};

    // 첫 번째 렌더 타깃의 블렌딩 설정
    auto& target = desc.RenderTarget[0];

    // 블렌딩 활성화
    target.BlendEnable = TRUE;

    // 원본 이미지의 RGB에 Alpha 적용
    target.SrcBlend =
        D3D11_BLEND_SRC_ALPHA;

    // 기존 화면의 RGB에 1 - Alpha 적용
    target.DestBlend =
        D3D11_BLEND_INV_SRC_ALPHA;

    // 두 색상을 더함
    target.BlendOp =
        D3D11_BLEND_OP_ADD;

    // 알파 채널 혼합 설정
    target.SrcBlendAlpha =
        D3D11_BLEND_ONE;

    target.DestBlendAlpha =
        D3D11_BLEND_INV_SRC_ALPHA;

    target.BlendOpAlpha =
        D3D11_BLEND_OP_ADD;

    // RGBA 모든 채널에 출력 허용
    target.RenderTargetWriteMask =
        D3D11_COLOR_WRITE_ENABLE_ALL;

    // 블렌딩 상태 생성
    return device->CreateBlendState(
        &desc,
        blendState.GetAddressOf()
    );
}