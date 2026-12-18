#pragma once

#include <Windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>
#include <d2d1_1.h>
#include <dwrite.h>
#include "SpriteAtlas.h"

class Texture;

/**
 * Renderer 클래스
 *
 * DirectX 11의 기본 그래픽 장치와
 * 화면 출력에 필요한 리소스를 관리한다.
 *
 * 주요 역할
 * - Device 및 DeviceContext 생성
 * - SwapChain 및 RenderTargetView 관리
 * - Viewport 설정
 * - 프레임 시작 및 종료
 * - 윈도우 크기 변경 처리
 * - Direct2D 기반 UI 렌더링 관리
 * - DirectWrite 기반 텍스트 출력 관리
 * - Direct3D와 Direct2D의 BackBuffer 공유
 */
class Renderer
{
public:
    Renderer() = default;
    ~Renderer() = default;

    // 복사 방지
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // DirectX 초기화
    HRESULT Initialize(HWND WindowHandle);

    // Direct3D의 아틀라스를 Direct2D에서도 읽도록 연결한다.
    HRESULT SetAtlas(const Texture& Atlas);

    // 렌더링 시작
    void BeginFrame();

    // Direct2D 배경 위에 Direct3D 스프라이트를 그리기 위해 기존 화면을 다시 연결한다.
    void BindFrameTarget();

    // 렌더링 종료
    HRESULT EndFrame();

    // UI 렌더링 시작
    void BeginUI();

    // UI 전체의 크기 및 위치 변환 설정
    void SetUITransform(
        float Scale,
        float OffsetX,
        float OffsetY
    );

    // UI 렌더링 종료
    HRESULT EndUI();

    // 무기 판정과 일치하는 원과 선을 화면 좌표로 표시한다.
    void DrawCircle(float X, float Y, float Radius, UINT32 Color, float Alpha = 1.0f);
    void DrawLine(float X1, float Y1, float X2, float Y2, float Width, UINT32 Color, float Alpha);

    // 현재 변환을 적용해 중심 좌표에 정사각형 스프라이트를 그린다.
    void DrawSprite(ESprite Sprite, float X, float Y, float Size, float Degrees = 0, float Opacity = 1);
    void DrawRing(float X, float Y, float Radius, float Thickness, UINT32 Color, float Opacity);

    // 사각형 UI 출력
    void DrawUIRect(
        float X,
        float Y,
        float Width,
        float Height,
        UINT32 Color,
        float Alpha = 1.0f,
        float Radius = 0.0f
    );

    // UI 텍스트 출력
    void DrawUIText(
        const wchar_t* Text,
        float X,
        float Y,
        float Width,
        float Height,
        UINT32 Color,
        bool bLargeText = false
    );

    // 윈도우 크기 변경
    HRESULT Resize(UINT Width, UINT Height);

    // 그래픽 장치 반환
    ID3D11Device* GetDevice() const
    {
        return Device.Get();
    }

    // 그래픽 렌더링 명령 인터페이스 반환
    ID3D11DeviceContext* GetDeviceContext() const
    {
        return DeviceContext.Get();
    }

    // 현재 렌더링 영역의 가로 크기
    float GetWidth() const
    {
        return Viewport.Width;
    }

    // 현재 렌더링 영역의 세로 크기
    float GetHeight() const
    {
        return Viewport.Height;
    }

private:
    // 그래픽 장치 생성
    HRESULT CreateDevice();

    // SwapChain 생성
    HRESULT CreateSwapChain(HWND WindowHandle);

    // 렌더링 대상 생성
    HRESULT CreateRenderTarget();

    // Direct2D 및 DirectWrite 초기화
    HRESULT CreateUIResources();

    // Direct2D 렌더링 대상 생성
    HRESULT CreateUIRenderTarget();

    // 그래픽 리소스 생성
    Microsoft::WRL::ComPtr<ID3D11Device>
        Device;

    // 렌더링 명령 관리
    Microsoft::WRL::ComPtr<ID3D11DeviceContext>
        DeviceContext;

    // 화면 출력 버퍼 관리
    Microsoft::WRL::ComPtr<IDXGISwapChain1>
        SwapChain;

    // 렌더링 대상
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView>
        RenderTargetView;

    // 렌더링 영역
    D3D11_VIEWPORT Viewport = {};

    // Direct2D 그래픽 장치
    Microsoft::WRL::ComPtr<ID2D1Device>
        D2DDevice;

    // Direct2D 렌더링 명령 관리
    Microsoft::WRL::ComPtr<ID2D1DeviceContext>
        D2DContext;

    // Direct2D 렌더링 대상
    Microsoft::WRL::ComPtr<ID2D1Bitmap1>
        D2DTargetBitmap;

    // 창 크기가 바뀌어도 아틀라스의 GPU 리소스는 그대로 유지한다.
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> AtlasBitmap;

    // UI 색상 표현용 브러시
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush>
        UIBrush;

    // DirectWrite 텍스트 생성 인터페이스
    Microsoft::WRL::ComPtr<IDWriteFactory>
        WriteFactory;

    // 일반 UI 텍스트 서식
    Microsoft::WRL::ComPtr<IDWriteTextFormat>
        NormalTextFormat;

    // 큰 제목용 텍스트 서식
    Microsoft::WRL::ComPtr<IDWriteTextFormat>
        LargeTextFormat;
};
