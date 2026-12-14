#include "SpriteRenderer.h"

#include <cstdint>
#include <iterator>

using namespace DirectX;

// 스프라이트 렌더링 시스템 초기화
HRESULT SpriteRenderer::Initialize(
    ID3D11Device* newDevice,
    ID3D11DeviceContext* context)
{
    // 매개변수 유효성 검사
    if (newDevice == nullptr ||
        context == nullptr)
    {
        return E_INVALIDARG;
    }

    // 기존 Renderer의 DirectX 객체 공유
    device = newDevice;
    deviceContext = context;

    // 셰이더 초기화
    HRESULT hr = colorShader.Initialize(
        device.Get()
    );

    if (FAILED(hr))
    {
        return hr;
    }

    // 공용 사각형 버퍼 생성
    hr = CreateQuadBuffers();

    if (FAILED(hr))
    {
        return hr;
    }

    // 변환 행렬 전달용 버퍼 생성
    hr = CreateConstantBuffer();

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

// 공용 사각형 정점 및 인덱스 버퍼 생성
HRESULT SpriteRenderer::CreateQuadBuffers()
{
    // 중심이 원점인 1 x 1 크기의 사각형
    // 화면 좌표계에 맞게 아래 방향이 +Y
    const ColorVertex vertices[] =
    {
        // V0 : 왼쪽 위
        {
            { -0.5f, -0.5f, 0.0f },
            { 1.0f, 1.0f, 1.0f, 1.0f },
            { 0.0f, 0.0f }
        },

        // V1 : 오른쪽 위
        {
            { 0.5f, -0.5f, 0.0f },
            { 1.0f, 1.0f, 1.0f, 1.0f },
            { 1.0f, 0.0f }
        },

        // V2 : 오른쪽 아래
        {
            { 0.5f, 0.5f, 0.0f },
            { 1.0f, 1.0f, 1.0f, 1.0f },
            { 1.0f, 1.0f }
        },

        // V3 : 왼쪽 아래
        {
            { -0.5f, 0.5f, 0.0f },
            { 1.0f, 1.0f, 1.0f, 1.0f },
            { 0.0f, 1.0f }
        }
    };

    // 정점 버퍼 생성
    D3D11_BUFFER_DESC vertexDesc = {};

    vertexDesc.Usage =
        D3D11_USAGE_IMMUTABLE;

    vertexDesc.ByteWidth =
        static_cast<UINT>(sizeof(vertices));

    vertexDesc.BindFlags =
        D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA vertexData = {};

    vertexData.pSysMem = vertices;

    HRESULT hr = device->CreateBuffer(
        &vertexDesc,
        &vertexData,
        quadVertexBuffer.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return hr;
    }

    // 사각형 인덱스 정의
    const std::uint16_t indices[] =
    {
        0, 1, 2,
        0, 2, 3
    };

    quadIndexCount = static_cast<UINT>(
        std::size(indices)
        );

    // 인덱스 버퍼 생성
    D3D11_BUFFER_DESC indexDesc = {};

    indexDesc.Usage =
        D3D11_USAGE_IMMUTABLE;

    indexDesc.ByteWidth =
        static_cast<UINT>(sizeof(indices));

    indexDesc.BindFlags =
        D3D11_BIND_INDEX_BUFFER;

    D3D11_SUBRESOURCE_DATA indexData = {};

    indexData.pSysMem = indices;

    return device->CreateBuffer(
        &indexDesc,
        &indexData,
        quadIndexBuffer.GetAddressOf()
    );
}

// 스프라이트 변환 행렬 전달용 버퍼 생성
HRESULT SpriteRenderer::CreateConstantBuffer()
{
    D3D11_BUFFER_DESC desc = {};

    // UpdateSubresource를 통해 갱신
    desc.Usage = D3D11_USAGE_DEFAULT;

    // 전달할 구조체의 전체 크기
    desc.ByteWidth = static_cast<UINT>(
        sizeof(SpriteConstantBuffer)
        );

    // Constant Buffer 용도 지정
    desc.BindFlags =
        D3D11_BIND_CONSTANT_BUFFER;

    // CPU 직접 매핑 미사용
    desc.CPUAccessFlags = 0;

    return device->CreateBuffer(
        &desc,
        nullptr,
        constantBuffer.GetAddressOf()
    );
}

// 텍스처 샘플링 상태 생성
HRESULT SpriteRenderer::CreateSamplerState()
{
    D3D11_SAMPLER_DESC desc = {};

    desc.Filter =
        D3D11_FILTER_MIN_MAG_MIP_LINEAR;

    desc.AddressU =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    desc.AddressV =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    desc.AddressW =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    desc.MaxAnisotropy = 1;

    desc.ComparisonFunc =
        D3D11_COMPARISON_NEVER;

    desc.MinLOD = 0.0f;
    desc.MaxLOD = D3D11_FLOAT32_MAX;

    return device->CreateSamplerState(
        &desc,
        samplerState.GetAddressOf()
    );
}

// 알파 블렌딩 상태 생성
HRESULT SpriteRenderer::CreateBlendState()
{
    D3D11_BLEND_DESC desc = {};

    auto& target = desc.RenderTarget[0];

    target.BlendEnable = TRUE;

    target.SrcBlend =
        D3D11_BLEND_SRC_ALPHA;

    target.DestBlend =
        D3D11_BLEND_INV_SRC_ALPHA;

    target.BlendOp =
        D3D11_BLEND_OP_ADD;

    target.SrcBlendAlpha =
        D3D11_BLEND_ONE;

    target.DestBlendAlpha =
        D3D11_BLEND_INV_SRC_ALPHA;

    target.BlendOpAlpha =
        D3D11_BLEND_OP_ADD;

    target.RenderTargetWriteMask =
        D3D11_COLOR_WRITE_ENABLE_ALL;

    return device->CreateBlendState(
        &desc,
        blendState.GetAddressOf()
    );
}

// 스프라이트 렌더링 준비
void SpriteRenderer::Begin(
    float screenWidth,
    float screenHeight)
{
    // 현재 화면 크기에 맞춘 직교 투영 행렬
    const XMMATRIX projectionMatrix =
        XMMatrixOrthographicOffCenterLH(
            0.0f,
            screenWidth,
            screenHeight,
            0.0f,
            0.0f,
            1.0f
        );

    XMStoreFloat4x4(
        &projection,
        projectionMatrix
    );

    // 공통 셰이더 연결
    colorShader.Bind(deviceContext.Get());

    const UINT stride = sizeof(ColorVertex);
    const UINT offset = 0;

    // 공통 정점 버퍼 연결
    deviceContext->IASetVertexBuffers(
        0,
        1,
        quadVertexBuffer.GetAddressOf(),
        &stride,
        &offset
    );

    // 공통 인덱스 버퍼 연결
    deviceContext->IASetIndexBuffer(
        quadIndexBuffer.Get(),
        DXGI_FORMAT_R16_UINT,
        0
    );

    // 삼각형 목록으로 도형 구성
    deviceContext->IASetPrimitiveTopology(
        D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST
    );

    // Vertex Shader의 b0 슬롯에 연결
    deviceContext->VSSetConstantBuffers(
        0,
        1,
        constantBuffer.GetAddressOf()
    );

    // Pixel Shader의 s0 슬롯에 연결
    deviceContext->PSSetSamplers(
        0,
        1,
        samplerState.GetAddressOf()
    );

    // 알파 블렌딩 설정
    deviceContext->OMSetBlendState(
        blendState.Get(),
        nullptr,
        0xFFFFFFFF
    );
}

// 지정한 위치와 크기, 회전으로 스프라이트 출력
void SpriteRenderer::Draw(
    const Texture& texture,
    float x,
    float y,
    float width,
    float height,
    float rotation)
{
    // 유효하지 않은 텍스처 및 크기 검사
    if (texture.GetSRV() == nullptr ||
        width <= 0.0f ||
        height <= 0.0f)
    {
        return;
    }

    // 1. 크기 변환 행렬
    const XMMATRIX scaleMatrix =
        XMMatrixScaling(
            width,
            height,
            1.0f
        );

    // 2. 회전 변환 행렬
    const XMMATRIX rotationMatrix =
        XMMatrixRotationZ(rotation);

    // 3. 위치 이동 행렬
    const XMMATRIX translationMatrix =
        XMMatrixTranslation(
            x,
            y,
            0.0f
        );

    // 4. 월드 행렬 계산
    const XMMATRIX world =
        scaleMatrix *
        rotationMatrix *
        translationMatrix;

    // 5. 직교 투영 행렬 획득
    const XMMATRIX projectionMatrix =
        XMLoadFloat4x4(&projection);

    // 6. 최종 변환 행렬 계산
    const XMMATRIX transform =
        world * projectionMatrix;

    // 7. GPU에 전달할 데이터 구성
    SpriteConstantBuffer data = {};

    XMStoreFloat4x4(
        &data.transform,
        transform
    );

    // 8. Constant Buffer 갱신
    deviceContext->UpdateSubresource(
        constantBuffer.Get(),
        0,
        nullptr,
        &data,
        0,
        0
    );

    // 9. 텍스처 연결
    ID3D11ShaderResourceView* srv =
        texture.GetSRV();

    deviceContext->PSSetShaderResources(
        0,
        1,
        &srv
    );

    // 10. 스프라이트 렌더링
    deviceContext->DrawIndexed(
        quadIndexCount,
        0,
        0
    );
}