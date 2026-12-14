#include "ColorShader.h"

#include <Windows.h>
#include <d3dcompiler.h>
#include <filesystem>
#include <cstddef>

#pragma comment(lib, "d3dcompiler.lib")

using Microsoft::WRL::ComPtr;

// 셰이더 및 Input Layout 초기화
HRESULT ColorShader::Initialize(ID3D11Device* device)
{
    // 유효하지 않은 Device 검사
    if (device == nullptr)
    {
        return E_INVALIDARG;
    }

    // 1. 실행 파일의 전체 경로 획득
    wchar_t executablePath[MAX_PATH] = {};

    const DWORD length = GetModuleFileNameW(
        nullptr,
        executablePath,
        MAX_PATH
    );

    if (length == 0)
    {
        return HRESULT_FROM_WIN32(GetLastError());
    }

    if (length >= MAX_PATH)
    {
        return HRESULT_FROM_WIN32(
            ERROR_INSUFFICIENT_BUFFER
        );
    }

    // 2. 실행 파일이 위치한 폴더 경로 추출
    const std::filesystem::path shaderDirectory =
        std::filesystem::path(executablePath)
        .parent_path();

    // 3. 셰이더 파일 경로 설정
    const auto vertexShaderPath =
        shaderDirectory / L"ColorVS.cso";

    const auto pixelShaderPath =
        shaderDirectory / L"ColorPS.cso";

    // 컴파일된 셰이더 바이트코드 저장
    ComPtr<ID3DBlob> vertexShaderBlob;
    ComPtr<ID3DBlob> pixelShaderBlob;

    // 4. Vertex Shader 파일 로드
    HRESULT hr = D3DReadFileToBlob(
        vertexShaderPath.c_str(),
        vertexShaderBlob.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringW(
            L"ColorVS.cso 로드 실패\n"
        );

        return hr;
    }

    // 5. Pixel Shader 파일 로드
    hr = D3DReadFileToBlob(
        pixelShaderPath.c_str(),
        pixelShaderBlob.GetAddressOf()
    );

    if (FAILED(hr))
    {
        OutputDebugStringW(
            L"ColorPS.cso 로드 실패\n"
        );

        return hr;
    }

    // 6. Vertex Shader 생성
    hr = device->CreateVertexShader(
        vertexShaderBlob->GetBufferPointer(),
        vertexShaderBlob->GetBufferSize(),
        nullptr,
        vertexShader.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return hr;
    }

    // 7. Pixel Shader 생성
    hr = device->CreatePixelShader(
        pixelShaderBlob->GetBufferPointer(),
        pixelShaderBlob->GetBufferSize(),
        nullptr,
        pixelShader.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return hr;
    }

    // 8. 정점 데이터의 메모리 구성 설정
    const D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        // 정점 위치
        {
            "POSITION",
            0,
            DXGI_FORMAT_R32G32B32_FLOAT,
            0,
            static_cast<UINT>(
                offsetof(ColorVertex, position)
            ),
            D3D11_INPUT_PER_VERTEX_DATA,
            0
        },

        // 정점 색상
        {
            "COLOR",
            0,
            DXGI_FORMAT_R32G32B32A32_FLOAT,
            0,
            static_cast<UINT>(
                offsetof(ColorVertex, color)
            ),
            D3D11_INPUT_PER_VERTEX_DATA,
            0
        },

        // 텍스처 좌표
        {
            "TEXCOORD",
            0,
            DXGI_FORMAT_R32G32_FLOAT,
            0,
            static_cast<UINT>(
                offsetof(ColorVertex, uv)
            ),
            D3D11_INPUT_PER_VERTEX_DATA,
            0
        }
    };

    // 9. Input Layout 생성
    hr = device->CreateInputLayout(
        layout,
        ARRAYSIZE(layout),
        vertexShaderBlob->GetBufferPointer(),
        vertexShaderBlob->GetBufferSize(),
        inputLayout.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return hr;
    }

    return S_OK;
}

// 그래픽스 파이프라인에 셰이더 연결
void ColorShader::Bind(
    ID3D11DeviceContext* deviceContext
) const
{
    // Input Layout 연결
    deviceContext->IASetInputLayout(
        inputLayout.Get()
    );

    // Vertex Shader 연결
    deviceContext->VSSetShader(
        vertexShader.Get(),
        nullptr,
        0
    );

    // Pixel Shader 연결
    deviceContext->PSSetShader(
        pixelShader.Get(),
        nullptr,
        0
    );
}