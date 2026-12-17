#include "Texture.h"

#include <Windows.h>
#include <wincodec.h>

#include <vector>
#include <limits>
#include <utility>

#pragma comment(lib, "windowscodecs.lib")

using Microsoft::WRL::ComPtr;

// 이미지 파일을 읽어 DirectX 텍스처 생성
HRESULT Texture::LoadFromFile(
    ID3D11Device* Device,
    const wchar_t* FilePath)
{
    // 매개변수 유효성 검사
    if (Device == nullptr ||
        FilePath == nullptr ||
        FilePath[0] == L'\0')
    {
        return E_INVALIDARG;
    }

    // ========================================
    // 1. WIC Factory 생성
    // ========================================

    ComPtr<IWICImagingFactory> Factory;

    HRESULT Result = CoCreateInstance(
        CLSID_WICImagingFactory,
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(Factory.GetAddressOf())
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // ========================================
    // 2. 이미지 파일 디코더 생성
    // ========================================

    ComPtr<IWICBitmapDecoder> Decoder;

    Result = Factory->CreateDecoderFromFilename(
        FilePath,
        nullptr,
        GENERIC_READ,
        WICDecodeMetadataCacheOnLoad,
        Decoder.GetAddressOf()
    );

    if (FAILED(Result))
    {
        OutputDebugStringW(
            L"이미지 파일 로드 실패 : "
        );

        OutputDebugStringW(FilePath);
        OutputDebugStringW(L"\n");

        return Result;
    }

    // ========================================
    // 3. 이미지 첫 번째 프레임 획득
    // ========================================

    ComPtr<IWICBitmapFrameDecode> Frame;

    Result = Decoder->GetFrame(
        0,
        Frame.GetAddressOf()
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // ========================================
    // 4. 이미지 크기 획득
    // ========================================

    UINT ImageWidth = 0;
    UINT ImageHeight = 0;

    Result = Frame->GetSize(
        &ImageWidth,
        &ImageHeight
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // 이미지 크기 유효성 검사
    if (ImageWidth == 0 ||
        ImageHeight == 0 ||
        ImageWidth > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION ||
        ImageHeight > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION)
    {
        return E_INVALIDARG;
    }

    // ========================================
    // 5. 이미지 포맷 변환기 생성
    // ========================================

    ComPtr<IWICFormatConverter> Converter;

    Result = Factory->CreateFormatConverter(
        Converter.GetAddressOf()
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // ========================================
    // 6. 두 렌더러에서 쓸 수 있도록 색상에 알파를 미리 곱한 BGRA로 변환
    // ========================================

    Result = Converter->Initialize(
        Frame.Get(),
        GUID_WICPixelFormat32bppPBGRA,
        WICBitmapDitherTypeNone,
        nullptr,
        0.0,
        WICBitmapPaletteTypeCustom
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // ========================================
    // 7. CPU 메모리에 픽셀 데이터 저장
    // ========================================

    constexpr UINT BytesPerPixel = 4;

    // 이미지 한 행의 바이트 크기
    const UINT RowPitch =
        ImageWidth * BytesPerPixel;

    // 전체 이미지 버퍼 크기
    const size_t BufferSize =
        static_cast<size_t>(RowPitch) * ImageHeight;

    // WIC CopyPixels의 크기 인자 범위 확인
    if (BufferSize >
        (std::numeric_limits<UINT>::max)())
    {
        return E_INVALIDARG;
    }

    // 픽셀 데이터 저장 공간 생성
    std::vector<BYTE> Pixels(BufferSize);

    // 변환한 이미지 데이터를 CPU 메모리에 복사
    Result = Converter->CopyPixels(
        nullptr,
        RowPitch,
        static_cast<UINT>(BufferSize),
        Pixels.data()
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // ========================================
    // 8. GPU 텍스처 설정
    // ========================================

    D3D11_TEXTURE2D_DESC TextureDesc = {};

    TextureDesc.Width = ImageWidth;
    TextureDesc.Height = ImageHeight;

    // 현재는 Mipmap을 사용하지 않음
    TextureDesc.MipLevels = 1;

    // 단일 텍스처
    TextureDesc.ArraySize = 1;

    // BGRA 8비트씩 사용
    TextureDesc.Format =
        DXGI_FORMAT_B8G8R8A8_UNORM;

    // 멀티샘플링 미사용
    TextureDesc.SampleDesc.Count = 1;
    TextureDesc.SampleDesc.Quality = 0;

    // Direct2D와 같은 GPU 표면을 공유한다.
    TextureDesc.Usage =
        D3D11_USAGE_DEFAULT;

    // 셰이더에서 읽을 리소스로 지정
    TextureDesc.BindFlags =
        D3D11_BIND_SHADER_RESOURCE;

    TextureDesc.CPUAccessFlags = 0;

    // ========================================
    // 9. 초기 텍스처 데이터 설정
    // ========================================

    D3D11_SUBRESOURCE_DATA InitialData = {};

    InitialData.pSysMem = Pixels.data();

    InitialData.SysMemPitch = RowPitch;

    // ========================================
    // 10. Texture2D 생성
    // ========================================

    ComPtr<ID3D11Texture2D> TextureResource;

    Result = Device->CreateTexture2D(
        &TextureDesc,
        &InitialData,
        TextureResource.GetAddressOf()
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // ========================================
    // 11. Shader Resource View 생성
    // ========================================

    ComPtr<ID3D11ShaderResourceView> NewSRV;

    Result = Device->CreateShaderResourceView(
        TextureResource.Get(),
        nullptr,
        NewSRV.GetAddressOf()
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // ========================================
    // 12. 생성된 리소스 저장
    // ========================================

    ShaderResourceView = std::move(NewSRV);

    Width = ImageWidth;
    Height = ImageHeight;

    return S_OK;
}