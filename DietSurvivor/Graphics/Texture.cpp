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
    ID3D11Device* device,
    const wchar_t* filePath)
{
    // 매개변수 유효성 검사
    if (device == nullptr ||
        filePath == nullptr ||
        filePath[0] == L'\0')
    {
        return E_INVALIDARG;
    }

    // ========================================
    // 1. WIC Factory 생성
    // ========================================

    ComPtr<IWICImagingFactory> factory;

    HRESULT hr = CoCreateInstance(
        CLSID_WICImagingFactory,
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(factory.GetAddressOf())
    );

    if (FAILED(hr))
    {
        return hr;
    }

    // ========================================
    // 2. 이미지 파일 디코더 생성
    // ========================================

    ComPtr<IWICBitmapDecoder> decoder;

    hr = factory->CreateDecoderFromFilename(
        filePath,
        nullptr,
        GENERIC_READ,
        WICDecodeMetadataCacheOnLoad,
        decoder.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringW(
            L"이미지 파일 로드 실패 : "
        );

        OutputDebugStringW(filePath);
        OutputDebugStringW(L"\n");

        return hr;
    }

    // ========================================
    // 3. 이미지 첫 번째 프레임 획득
    // ========================================

    ComPtr<IWICBitmapFrameDecode> frame;

    hr = decoder->GetFrame(
        0,
        frame.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return hr;
    }

    // ========================================
    // 4. 이미지 크기 획득
    // ========================================

    UINT imageWidth = 0;
    UINT imageHeight = 0;

    hr = frame->GetSize(
        &imageWidth,
        &imageHeight
    );

    if (FAILED(hr))
    {
        return hr;
    }

    // 이미지 크기 유효성 검사
    if (imageWidth == 0 ||
        imageHeight == 0 ||
        imageWidth > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION ||
        imageHeight > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION)
    {
        return E_INVALIDARG;
    }

    // ========================================
    // 5. 이미지 포맷 변환기 생성
    // ========================================

    ComPtr<IWICFormatConverter> converter;

    hr = factory->CreateFormatConverter(
        converter.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return hr;
    }

    // ========================================
    // 6. RGBA 32비트 형식으로 변환
    // ========================================

    hr = converter->Initialize(
        frame.Get(),
        GUID_WICPixelFormat32bppRGBA,
        WICBitmapDitherTypeNone,
        nullptr,
        0.0,
        WICBitmapPaletteTypeCustom
    );

    if (FAILED(hr))
    {
        return hr;
    }

    // ========================================
    // 7. CPU 메모리에 픽셀 데이터 저장
    // ========================================

    constexpr UINT bytesPerPixel = 4;

    // 이미지 한 행의 바이트 크기
    const UINT rowPitch =
        imageWidth * bytesPerPixel;

    // 전체 이미지 버퍼 크기
    const size_t bufferSize =
        static_cast<size_t>(rowPitch) * imageHeight;

    // WIC CopyPixels의 크기 인자 범위 확인
    if (bufferSize >
        (std::numeric_limits<UINT>::max)())
    {
        return E_INVALIDARG;
    }

    // 픽셀 데이터 저장 공간 생성
    std::vector<BYTE> pixels(bufferSize);

    // 변환한 이미지 데이터를 CPU 메모리에 복사
    hr = converter->CopyPixels(
        nullptr,
        rowPitch,
        static_cast<UINT>(bufferSize),
        pixels.data()
    );

    if (FAILED(hr))
    {
        return hr;
    }

    // ========================================
    // 8. GPU 텍스처 설정
    // ========================================

    D3D11_TEXTURE2D_DESC textureDesc = {};

    textureDesc.Width = imageWidth;
    textureDesc.Height = imageHeight;

    // 현재는 Mipmap을 사용하지 않음
    textureDesc.MipLevels = 1;

    // 단일 텍스처
    textureDesc.ArraySize = 1;

    // RGBA 8비트씩 사용
    textureDesc.Format =
        DXGI_FORMAT_R8G8B8A8_UNORM;

    // 멀티샘플링 미사용
    textureDesc.SampleDesc.Count = 1;
    textureDesc.SampleDesc.Quality = 0;

    // 생성 이후 데이터 수정 없음
    textureDesc.Usage =
        D3D11_USAGE_IMMUTABLE;

    // 셰이더에서 읽을 리소스로 지정
    textureDesc.BindFlags =
        D3D11_BIND_SHADER_RESOURCE;

    textureDesc.CPUAccessFlags = 0;

    // ========================================
    // 9. 초기 텍스처 데이터 설정
    // ========================================

    D3D11_SUBRESOURCE_DATA initialData = {};

    initialData.pSysMem = pixels.data();

    initialData.SysMemPitch = rowPitch;

    // ========================================
    // 10. Texture2D 생성
    // ========================================

    ComPtr<ID3D11Texture2D> texture;

    hr = device->CreateTexture2D(
        &textureDesc,
        &initialData,
        texture.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return hr;
    }

    // ========================================
    // 11. Shader Resource View 생성
    // ========================================

    ComPtr<ID3D11ShaderResourceView> newSRV;

    hr = device->CreateShaderResourceView(
        texture.Get(),
        nullptr,
        newSRV.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return hr;
    }

    // ========================================
    // 12. 생성된 리소스 저장
    // ========================================

    shaderResourceView = std::move(newSRV);

    width = imageWidth;
    height = imageHeight;

    return S_OK;
}