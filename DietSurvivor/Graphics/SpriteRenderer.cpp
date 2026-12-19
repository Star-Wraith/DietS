#include "SpriteRenderer.h"

#include <cstdint>
#include <cstring>
#include <iterator>

using namespace DirectX;

// 스프라이트 렌더링 시스템 초기화
HRESULT SpriteRenderer::Initialize(
    ID3D11Device* InDevice,
    ID3D11DeviceContext* InDeviceContext)
{
    // 매개변수 유효성 검사
    if (InDevice == nullptr ||
        InDeviceContext == nullptr)
    {
        return E_INVALIDARG;
    }

    // 기존 Renderer의 DirectX 객체 공유
    Device = InDevice;
    DeviceContext = InDeviceContext;

    // 셰이더 초기화
    HRESULT Result = SpriteShader.Initialize(
        Device.Get()
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // 공용 사각형 버퍼 생성
    Result = CreateQuadBuffers();

    if (FAILED(Result))
    {
        return Result;
    }

    // 변환 행렬 전달용 버퍼 생성
    Result = CreateInstanceBuffer();

    if (FAILED(Result))
    {
        return Result;
    }

    // 샘플러 생성
    Result = CreateSamplerState();

    if (FAILED(Result))
    {
        return Result;
    }

    // 알파 블렌딩 생성
    Result = CreateBlendState();

    if (FAILED(Result))
    {
        return Result;
    }

    return S_OK;
}

// 공용 사각형 정점 및 인덱스 버퍼 생성
HRESULT SpriteRenderer::CreateQuadBuffers()
{
    // 중심이 원점인 1 x 1 크기의 사각형
    // 화면 좌표계에 맞게 아래 방향이 +Y
    const FColorVertex Vertices[] =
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
    D3D11_BUFFER_DESC VertexDesc = {};

    VertexDesc.Usage =
        D3D11_USAGE_IMMUTABLE;

    VertexDesc.ByteWidth =
        static_cast<UINT>(sizeof(Vertices));

    VertexDesc.BindFlags =
        D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA VertexData = {};

    VertexData.pSysMem = Vertices;

    HRESULT Result = Device->CreateBuffer(
        &VertexDesc,
        &VertexData,
        QuadVertexBuffer.GetAddressOf()
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // 사각형 인덱스 정의
    const std::uint16_t Indices[] =
    {
        0, 1, 2,
        0, 2, 3
    };

    QuadIndexCount = static_cast<UINT>(
        std::size(Indices)
        );

    // 인덱스 버퍼 생성
    D3D11_BUFFER_DESC IndexDesc = {};

    IndexDesc.Usage =
        D3D11_USAGE_IMMUTABLE;

    IndexDesc.ByteWidth =
        static_cast<UINT>(sizeof(Indices));

    IndexDesc.BindFlags =
        D3D11_BIND_INDEX_BUFFER;

    D3D11_SUBRESOURCE_DATA IndexData = {};

    IndexData.pSysMem = Indices;

    return Device->CreateBuffer(
        &IndexDesc,
        &IndexData,
        QuadIndexBuffer.GetAddressOf()
    );
}

// 여러 스프라이트의 변환과 UV를 한 번의 Map으로 전송한다.
HRESULT SpriteRenderer::CreateInstanceBuffer()
{
    Instances.reserve(BatchCapacity);
    D3D11_BUFFER_DESC Desc{};
    Desc.Usage = D3D11_USAGE_DYNAMIC;
    Desc.ByteWidth = sizeof(FSpriteInstance) * BatchCapacity;
    Desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    Desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    return Device->CreateBuffer(&Desc, nullptr, InstanceBuffer.GetAddressOf());
}

// 텍스처 샘플링 상태 생성
HRESULT SpriteRenderer::CreateSamplerState()
{
    D3D11_SAMPLER_DESC Desc = {};

    Desc.Filter =
        D3D11_FILTER_MIN_MAG_MIP_POINT;

    Desc.AddressU =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    Desc.AddressV =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    Desc.AddressW =
        D3D11_TEXTURE_ADDRESS_CLAMP;

    Desc.MaxAnisotropy = 1;

    Desc.ComparisonFunc =
        D3D11_COMPARISON_NEVER;

    Desc.MinLOD = 0.0f;
    Desc.MaxLOD = D3D11_FLOAT32_MAX;

    return Device->CreateSamplerState(
        &Desc,
        SamplerState.GetAddressOf()
    );
}

// 알파 블렌딩 상태 생성
HRESULT SpriteRenderer::CreateBlendState()
{
    D3D11_BLEND_DESC Desc = {};

    auto& Target = Desc.RenderTarget[0];

    Target.BlendEnable = TRUE;

    // WIC가 이미 RGB에 알파를 곱했으므로 다시 곱하면 외곽선이 어두워진다.
    Target.SrcBlend =
        D3D11_BLEND_ONE;

    Target.DestBlend =
        D3D11_BLEND_INV_SRC_ALPHA;

    Target.BlendOp =
        D3D11_BLEND_OP_ADD;

    Target.SrcBlendAlpha =
        D3D11_BLEND_ONE;

    Target.DestBlendAlpha =
        D3D11_BLEND_INV_SRC_ALPHA;

    Target.BlendOpAlpha =
        D3D11_BLEND_OP_ADD;

    Target.RenderTargetWriteMask =
        D3D11_COLOR_WRITE_ENABLE_ALL;

    return Device->CreateBlendState(
        &Desc,
        BlendState.GetAddressOf()
    );
}

// 스프라이트 렌더링 준비
void SpriteRenderer::Begin(
    float ScreenWidth,
    float ScreenHeight)
{
    // 현재 화면 크기에 맞춘 직교 투영 행렬
    const XMMATRIX ProjectionMatrix =
        XMMatrixOrthographicOffCenterLH(
            0.0f,
            ScreenWidth,
            ScreenHeight,
            0.0f,
            0.0f,
            1.0f
        );

    XMStoreFloat4x4(
        &Projection,
        ProjectionMatrix
    );

    // 공통 셰이더 연결
    SpriteShader.Bind(DeviceContext.Get());

    BatchResult = S_OK;
    const UINT Strides[] = { sizeof(FColorVertex), sizeof(FSpriteInstance) };
    const UINT Offsets[] = { 0, 0 };
    ID3D11Buffer* Buffers[] = { QuadVertexBuffer.Get(), InstanceBuffer.Get() };
    DeviceContext->IASetVertexBuffers(0, 2, Buffers, Strides, Offsets);

    // 공통 인덱스 버퍼 연결
    DeviceContext->IASetIndexBuffer(
        QuadIndexBuffer.Get(),
        DXGI_FORMAT_R16_UINT,
        0
    );

    // 삼각형 목록으로 도형 구성
    DeviceContext->IASetPrimitiveTopology(
        D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST
    );

    // Pixel Shader의 s0 슬롯에 연결
    DeviceContext->PSSetSamplers(
        0,
        1,
        SamplerState.GetAddressOf()
    );

    // 알파 블렌딩 설정
    DeviceContext->OMSetBlendState(
        BlendState.Get(),
        nullptr,
        0xFFFFFFFF
    );
}

// 지정한 위치와 크기, 회전으로 스프라이트 출력
void SpriteRenderer::Draw(
    const Texture& InTexture,
    ESprite Sprite,
    float X,
    float Y,
    float Width,
    float Height,
    float Rotation,
    bool bFlipX,
    float HitFlash)
{
    // 유효하지 않은 텍스처 및 크기 검사
    if (InTexture.GetSRV() == nullptr ||
        Width <= 0.0f ||
        Height <= 0.0f)
    {
        return;
    }

    // 1. 크기 변환 행렬
    const XMMATRIX ScaleMatrix =
        XMMatrixScaling(
            Width,
            Height,
            1.0f
        );

    // 2. 회전 변환 행렬
    const XMMATRIX RotationMatrix =
        XMMatrixRotationZ(Rotation);

    // 3. 위치 이동 행렬
    const XMMATRIX TranslationMatrix =
        XMMatrixTranslation(
            X,
            Y,
            0.0f
        );

    // 4. 월드 행렬 계산
    const XMMATRIX World =
        ScaleMatrix *
        RotationMatrix *
        TranslationMatrix;

    // 5. 직교 투영 행렬 획득
    const XMMATRIX ProjectionMatrix =
        XMLoadFloat4x4(&Projection);

    // 6. 최종 변환 행렬 계산
    const XMMATRIX Transform =
        World * ProjectionMatrix;

    // 7. GPU에 전달할 데이터 구성
    // 투명한 경계가 겹칠 때의 순서를 보존하기 위해 다른 텍스처를 건너뛰어 묶지 않는다.
    if (Instances.size() == BatchCapacity || BatchTexture.Get() != InTexture.GetSRV())
    {
        Flush();
        BatchTexture = InTexture.GetSRV();
    }
    if (FAILED(BatchResult)) return;
    auto& BufferData = Instances.emplace_back();

    XMStoreFloat4x4(
        &BufferData.Transform,
        Transform
    );

    // 사각형 전체를 덮는 0~1 UV를 선택한 한 칸 안으로 옮긴다.
    const auto Region = SpriteAtlas::GetRegion(Sprite);
    BufferData.UVRect = {
        Region.X / SpriteAtlas::Width, Region.Y / SpriteAtlas::Height,
        1.0f / SpriteAtlas::Columns, 1.0f / SpriteAtlas::Rows
    };

    // 왼쪽을 향할 때 같은 칸의 오른쪽부터 읽는다. 사각형과 충돌 좌표는 그대로 둔다.
    if (bFlipX)
    {
        BufferData.UVRect.x += BufferData.UVRect.z;
        BufferData.UVRect.z = -BufferData.UVRect.z;
    }

    BufferData.HitFlash = HitFlash;
}

void SpriteRenderer::Flush()
{
    if (Instances.empty()) return;
    const UINT Count = static_cast<UINT>(Instances.size());
    D3D11_MAPPED_SUBRESOURCE Mapped{};
    BatchResult = DeviceContext->Map(InstanceBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &Mapped);
    if (SUCCEEDED(BatchResult))
    {
        std::memcpy(Mapped.pData, Instances.data(), Count * sizeof(FSpriteInstance));
        DeviceContext->Unmap(InstanceBuffer.Get(), 0);
        DeviceContext->PSSetShaderResources(0, 1, BatchTexture.GetAddressOf());
        DeviceContext->DrawIndexedInstanced(QuadIndexCount, Count, 0, 0, 0);
    }
    Instances.clear();
}

HRESULT SpriteRenderer::End()
{
    Flush();
    BatchTexture.Reset();
    return BatchResult;
}
