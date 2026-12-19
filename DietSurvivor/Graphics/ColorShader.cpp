#include "ColorShader.h"

#include <Windows.h>
#include <d3dcompiler.h>
#include <filesystem>
#include <cstddef>

#pragma comment(lib, "d3dcompiler.lib")

using Microsoft::WRL::ComPtr;

// 셰이더 및 Input Layout 초기화
HRESULT ColorShader::Initialize(ID3D11Device* Device)
{
    // 유효하지 않은 Device 검사
    if (Device == nullptr)
    {
        return E_INVALIDARG;
    }

    // 1. 실행 파일의 전체 경로 획득
    wchar_t ExecutablePath[MAX_PATH] = {};

    const DWORD Length = GetModuleFileNameW(
        nullptr,
        ExecutablePath,
        MAX_PATH
    );

    if (Length == 0)
    {
        return HRESULT_FROM_WIN32(GetLastError());
    }

    if (Length >= MAX_PATH)
    {
        return HRESULT_FROM_WIN32(
            ERROR_INSUFFICIENT_BUFFER
        );
    }

    // 2. 실행 파일이 위치한 폴더 경로 추출
    const std::filesystem::path ShaderDirectory =
        std::filesystem::path(ExecutablePath)
        .parent_path();

    // 3. 셰이더 파일 경로 설정
    const auto VertexShaderPath =
        ShaderDirectory / L"ColorVS.cso";

    const auto PixelShaderPath =
        ShaderDirectory / L"ColorPS.cso";

    // 컴파일된 셰이더 바이트코드 저장
    ComPtr<ID3DBlob> VertexShaderBlob;
    ComPtr<ID3DBlob> PixelShaderBlob;

    // 4. Vertex Shader 파일 로드
    HRESULT Result = D3DReadFileToBlob(
        VertexShaderPath.c_str(),
        VertexShaderBlob.GetAddressOf()
    );

    if (FAILED(Result))
    {
        OutputDebugStringW(
            L"ColorVS.cso 로드 실패\n"
        );

        return Result;
    }

    // 5. Pixel Shader 파일 로드
    Result = D3DReadFileToBlob(
        PixelShaderPath.c_str(),
        PixelShaderBlob.GetAddressOf()
    );

    if (FAILED(Result))
    {
        OutputDebugStringW(
            L"ColorPS.cso 로드 실패\n"
        );

        return Result;
    }

    // 6. Vertex Shader 생성
    Result = Device->CreateVertexShader(
        VertexShaderBlob->GetBufferPointer(),
        VertexShaderBlob->GetBufferSize(),
        nullptr,
        VertexShader.GetAddressOf()
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // 7. Pixel Shader 생성
    Result = Device->CreatePixelShader(
        PixelShaderBlob->GetBufferPointer(),
        PixelShaderBlob->GetBufferSize(),
        nullptr,
        PixelShader.GetAddressOf()
    );

    if (FAILED(Result))
    {
        return Result;
    }

    // 8. 정점 데이터의 메모리 구성 설정
    const D3D11_INPUT_ELEMENT_DESC Layout[] =
    {
        // 정점 위치
        {
            "POSITION",
            0,
            DXGI_FORMAT_R32G32B32_FLOAT,
            0,
            static_cast<UINT>(
                offsetof(FColorVertex, Position)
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
                offsetof(FColorVertex, Color)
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
                offsetof(FColorVertex, UV)
            ),
            D3D11_INPUT_PER_VERTEX_DATA,
            0
        },
        // 슬롯 0의 사각형은 공유하고 슬롯 1의 인스턴스 데이터만 교체한다.
        { "TRANSFORM", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 0,  D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TRANSFORM", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TRANSFORM", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TRANSFORM", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "TEXCOORD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, offsetof(FSpriteInstance, UVRect), D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "FLASH", 0, DXGI_FORMAT_R32_FLOAT, 1, offsetof(FSpriteInstance, HitFlash), D3D11_INPUT_PER_INSTANCE_DATA, 1 }
    };

    // 9. Input Layout 생성
    Result = Device->CreateInputLayout(
        Layout,
        ARRAYSIZE(Layout),
        VertexShaderBlob->GetBufferPointer(),
        VertexShaderBlob->GetBufferSize(),
        InputLayout.GetAddressOf()
    );

    if (FAILED(Result))
    {
        return Result;
    }

    return S_OK;
}

// 그래픽스 파이프라인에 셰이더 연결
void ColorShader::Bind(
    ID3D11DeviceContext* DeviceContext
) const
{
    // Input Layout 연결
    DeviceContext->IASetInputLayout(
        InputLayout.Get()
    );

    // Vertex Shader 연결
    DeviceContext->VSSetShader(
        VertexShader.Get(),
        nullptr,
        0
    );

    // Pixel Shader 연결
    DeviceContext->PSSetShader(
        PixelShader.Get(),
        nullptr,
        0
    );
}