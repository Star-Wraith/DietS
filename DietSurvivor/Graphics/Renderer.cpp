#include "Renderer.h"
#include "Texture.h"

#include <cwchar>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")

using Microsoft::WRL::ComPtr;

// DirectX 기본 그래픽 시스템 초기화
HRESULT Renderer::Initialize(HWND WindowHandle)
{
    // Direct3D 그래픽 장치 생성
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

    // Direct2D 및 DirectWrite 초기화
    Result = CreateUIResources();

    if (FAILED(Result))
    {
        return Result;
    }

    // Direct3D 및 Direct2D 렌더링 대상 생성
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
        D3D11_CREATE_DEVICE_BGRA_SUPPORT,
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

    Desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;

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

// Direct2D 및 DirectWrite 초기화
HRESULT Renderer::CreateUIResources()
{
    // 기존 Direct3D 장치에서 DXGI 장치 획득
    ComPtr<IDXGIDevice> DXGIDevice;

    HRESULT Result = Device.As(&DXGIDevice);

    if (FAILED(Result))
    {
        return Result;
    }

    // Direct2D 장치 생성
    Result = D2D1CreateDevice(
        DXGIDevice.Get(),
        nullptr,
        D2DDevice.GetAddressOf()
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // Direct2D 렌더링 컨텍스트 생성
    Result = D2DDevice->CreateDeviceContext(
        D2D1_DEVICE_CONTEXT_OPTIONS_NONE,
        D2DContext.GetAddressOf()
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // 게임 화면 좌표와 UI 좌표의 기준 통일
    D2DContext->SetDpi(96.0f, 96.0f);

    // UI 색상 표현용 브러시 생성
    Result = D2DContext->CreateSolidColorBrush(
        D2D1::ColorF(D2D1::ColorF::White),
        UIBrush.GetAddressOf()
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // DirectWrite Factory 생성
    Result = DWriteCreateFactory(
        DWRITE_FACTORY_TYPE_SHARED,
        __uuidof(IDWriteFactory),
        reinterpret_cast<IUnknown**>(
            WriteFactory.GetAddressOf()
            )
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // 일반 텍스트 서식 생성
    Result = WriteFactory->CreateTextFormat(
        L"Malgun Gothic",
        nullptr,
        DWRITE_FONT_WEIGHT_NORMAL,
        DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL,
        22.0f,
        L"ko-KR",
        NormalTextFormat.GetAddressOf()
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // 제목 텍스트 서식 생성
    Result = WriteFactory->CreateTextFormat(
        L"Malgun Gothic",
        nullptr,
        DWRITE_FONT_WEIGHT_BOLD,
        DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL,
        36.0f,
        L"ko-KR",
        LargeTextFormat.GetAddressOf()
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // 일반 텍스트 가로 중앙 정렬
    Result = NormalTextFormat->SetTextAlignment(
        DWRITE_TEXT_ALIGNMENT_CENTER
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // 일반 텍스트 세로 중앙 정렬
    Result = NormalTextFormat->SetParagraphAlignment(
        DWRITE_PARAGRAPH_ALIGNMENT_CENTER
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // 제목 가로 중앙 정렬
    Result = LargeTextFormat->SetTextAlignment(
        DWRITE_TEXT_ALIGNMENT_CENTER
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // 제목 세로 중앙 정렬
    Result = LargeTextFormat->SetParagraphAlignment(
        DWRITE_PARAGRAPH_ALIGNMENT_CENTER
    );

    if (FAILED(Result))
    {
        return Result;
    }

    return S_OK;
}

// Direct3D BackBuffer를 Direct2D 렌더링 대상으로 연결
HRESULT Renderer::CreateUIRenderTarget()
{
    // BackBuffer의 DXGI Surface 획득
    ComPtr<IDXGISurface> Surface;

    HRESULT Result = SwapChain->GetBuffer(
        0,
        IID_PPV_ARGS(Surface.GetAddressOf())
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // Direct2D Bitmap 설정
    D2D1_BITMAP_PROPERTIES1 Properties = {};

    Properties.pixelFormat.format =
        DXGI_FORMAT_B8G8R8A8_UNORM;

    Properties.pixelFormat.alphaMode =
        D2D1_ALPHA_MODE_IGNORE;

    Properties.dpiX = 96.0f;
    Properties.dpiY = 96.0f;

    Properties.bitmapOptions =
        D2D1_BITMAP_OPTIONS_TARGET |
        D2D1_BITMAP_OPTIONS_CANNOT_DRAW;

    // DXGI Surface 기반 Bitmap 생성
    Result = D2DContext->CreateBitmapFromDxgiSurface(
        Surface.Get(),
        &Properties,
        D2DTargetBitmap.GetAddressOf()
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // Direct2D의 렌더링 대상으로 지정
    D2DContext->SetTarget(
        D2DTargetBitmap.Get()
    );

    return S_OK;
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

    // Direct2D 렌더링 대상 연결
    return CreateUIRenderTarget();
}

// 배경을 지우지 않고 렌더링 대상과 뷰포트만 복구한다.
void Renderer::BindFrameTarget()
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

}

// 프레임 시작 시 한 번만 배경색을 지운다.
void Renderer::BeginFrame()
{
    BindFrameTarget();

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

// UI 렌더링 시작
void Renderer::BeginUI()
{
    // Direct3D 렌더링 대상 연결 해제
    DeviceContext->OMSetRenderTargets(
        0,
        nullptr,
        nullptr
    );

    // Direct2D 그리기 시작
    D2DContext->BeginDraw();

    // UI 변환 행렬 초기화
    D2DContext->SetTransform(
        D2D1::Matrix3x2F::Identity()
    );
}

// UI 전체의 크기 및 위치 변환 설정
void Renderer::SetUITransform(
    float Scale,
    float OffsetX,
    float OffsetY)
{
    // 2차원 크기 및 이동 변환 행렬 생성
    const D2D1::Matrix3x2F Transform(
        Scale, 0.0f,
        0.0f, Scale,
        OffsetX, OffsetY
    );

    // 이후 출력되는 UI에 변환 행렬 적용
    D2DContext->SetTransform(Transform);
}

// UI 렌더링 종료
HRESULT Renderer::EndUI()
{
    return D2DContext->EndDraw();
}

// 사각형 UI 출력
void Renderer::DrawUIRect(
    float X,
    float Y,
    float Width,
    float Height,
    UINT32 Color,
    float Alpha,
    float Radius)
{
    // 유효하지 않은 크기 검사
    if (Width <= 0.0f || Height <= 0.0f)
    {
        return;
    }

    // 브러시 색상 설정
    UIBrush->SetColor(
        D2D1::ColorF(Color, Alpha)
    );

    // 사각형 영역 생성
    const D2D1_RECT_F Rect = D2D1::RectF(
        X,
        Y,
        X + Width,
        Y + Height
    );

    // 둥근 사각형 출력
    if (Radius > 0.0f)
    {
        const D2D1_ROUNDED_RECT RoundedRect =
            D2D1::RoundedRect(
                Rect,
                Radius,
                Radius
            );

        D2DContext->FillRoundedRectangle(
            RoundedRect,
            UIBrush.Get()
        );

        return;
    }

    // 일반 사각형 출력
    D2DContext->FillRectangle(
        Rect,
        UIBrush.Get()
    );
}

// UI 텍스트 출력
void Renderer::DrawUIText(
    const wchar_t* Text,
    float X,
    float Y,
    float Width,
    float Height,
    UINT32 Color,
    bool bLargeText)
{
    // 유효하지 않은 문자열 검사
    if (Text == nullptr || Text[0] == L'\0')
    {
        return;
    }

    // 유효하지 않은 출력 영역 검사
    if (Width <= 0.0f || Height <= 0.0f)
    {
        return;
    }

    // 텍스트 색상 설정
    UIBrush->SetColor(
        D2D1::ColorF(Color)
    );

    // 텍스트 출력 영역 생성
    const D2D1_RECT_F TextRect = D2D1::RectF(
        X,
        Y,
        X + Width,
        Y + Height
    );

    // 사용할 텍스트 서식 결정
    IDWriteTextFormat* TextFormat =
        bLargeText
        ? LargeTextFormat.Get()
        : NormalTextFormat.Get();

    // 문자열 길이 계산
    const UINT32 TextLength =
        static_cast<UINT32>(
            std::wcslen(Text)
            );

    // 텍스트 출력
    D2DContext->DrawText(
        Text,
        TextLength,
        TextFormat,
        TextRect,
        UIBrush.Get(),
        D2D1_DRAW_TEXT_OPTIONS_CLIP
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

    // Direct2D 렌더링 대상 연결 해제
    D2DContext->SetTarget(nullptr);

    // Direct2D Bitmap 참조 해제
    D2DTargetBitmap.Reset();

    // Direct3D 렌더링 대상 연결 해제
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

    // Direct3D 및 Direct2D 렌더링 대상 재생성
    return CreateRenderTarget();
}


void Renderer::DrawCircle(float X, float Y, float Radius, UINT32 Color, float Alpha)
{
    const auto Circle = D2D1::Ellipse(D2D1::Point2F(X, Y), Radius, Radius);
    UIBrush->SetColor(D2D1::ColorF(Color, Alpha));
    D2DContext->FillEllipse(Circle, UIBrush.Get());
    UIBrush->SetColor(D2D1::ColorF(Color));
    D2DContext->DrawEllipse(Circle, UIBrush.Get(), 1.5f);
}

void Renderer::DrawLine(float X1, float Y1, float X2, float Y2, float Width, UINT32 Color, float Alpha)
{
    UIBrush->SetColor(D2D1::ColorF(Color, Alpha));
    D2DContext->DrawLine(D2D1::Point2F(X1, Y1), D2D1::Point2F(X2, Y2), UIBrush.Get(), Width);
}

HRESULT Renderer::SetAtlas(const Texture& Atlas)
{
    if (!Atlas.GetSRV() || Atlas.GetWidth() != SpriteAtlas::Width || Atlas.GetHeight() != SpriteAtlas::Height)
    {
        return E_INVALIDARG;
    }

    // SRV가 바라보는 표면을 직접 사용해 PNG 디코딩과 GPU 업로드를 한 번만 한다.
    Microsoft::WRL::ComPtr<ID3D11Resource> Resource;
    Atlas.GetSRV()->GetResource(Resource.GetAddressOf());
    Microsoft::WRL::ComPtr<IDXGISurface> Surface;
    const HRESULT Result = Resource.As(&Surface);
    if (FAILED(Result))
    {
        return Result;
    }

    D2D1_BITMAP_PROPERTIES1 Properties{};
    Properties.pixelFormat = { DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED };
    Properties.dpiX = Properties.dpiY = 96.0f;
    return D2DContext->CreateBitmapFromDxgiSurface(
        Surface.Get(), &Properties, AtlasBitmap.ReleaseAndGetAddressOf());
}

void Renderer::DrawRing(float X, float Y, float Radius, float Thickness, UINT32 Color, float Opacity)
{
    UIBrush->SetColor(D2D1::ColorF(Color, Opacity));
    D2DContext->DrawEllipse(D2D1::Ellipse({ X, Y }, Radius, Radius), UIBrush.Get(), Thickness);
}

void Renderer::DrawSprite(ESprite Sprite, float X, float Y, float Size, float Degrees, float Opacity)
{
    const auto Region = SpriteAtlas::GetRegion(Sprite);
    const D2D1_RECT_F Source{ Region.X, Region.Y, Region.X + SpriteAtlas::Side, Region.Y + SpriteAtlas::Side };
    const float Half = Size * 0.5f;
    const D2D1_RECT_F Destination{ X - Half, Y - Half, X + Half, Y + Half };

    // 확대할 때 주변 픽셀을 섞지 않아 작은 아이콘의 윤곽도 선명하게 유지한다.
    D2D1::Matrix3x2F Previous;
    if (Degrees != 0)
    {
        D2DContext->GetTransform(&Previous);
        D2DContext->SetTransform(D2D1::Matrix3x2F::Rotation(Degrees, { X, Y }) * Previous);
    }
    D2DContext->DrawBitmap(AtlasBitmap.Get(), &Destination, Opacity,
        D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR, &Source, nullptr);
    if (Degrees != 0) D2DContext->SetTransform(Previous);
}
