#pragma once

#include <d3d11.h>
#include <wrl/client.h>

/**
 * Texture 클래스
 *
 * 이미지 파일을 DirectX 11에서 사용할 수 있는
 * 텍스처 리소스로 변환하고 관리하는 클래스.
 *
 * 주요 역할
 * - WIC를 이용한 이미지 파일 디코딩
 * - 이미지 데이터를 알파를 미리 곱한 BGRA 형식으로 변환
 * - GPU Texture2D 생성
 * - Shader Resource View 생성 및 관리
 * - 이미지의 가로 및 세로 크기 제공
 */
class Texture
{
public:
    Texture() = default;
    ~Texture() = default;

    // 텍스처 관리 객체 복사 방지
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    // 이미지 파일을 읽어 GPU 텍스처 생성
    HRESULT LoadFromFile(
        ID3D11Device* Device,
        const wchar_t* FilePath
    );

    // 셰이더에서 사용할 SRV 반환
    ID3D11ShaderResourceView* GetSRV() const
    {
        return ShaderResourceView.Get();
    }

    // 텍스처 가로 크기 반환
    UINT GetWidth() const
    {
        return Width;
    }

    // 텍스처 세로 크기 반환
    UINT GetHeight() const
    {
        return Height;
    }

private:
    // 셰이더에서 텍스처에 접근하기 위한 View
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>
        ShaderResourceView;

    // 원본 이미지의 가로 크기
    UINT Width = 0;

    // 원본 이미지의 세로 크기
    UINT Height = 0;
};