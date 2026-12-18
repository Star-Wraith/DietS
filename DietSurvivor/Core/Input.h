#pragma once

#include <bitset>
#include <cstddef>

/**
 * FPointer 구조체
 *
 * 클릭의 시작과 끝을 함께 보관해 누른 채 다른 버튼으로 이동한 경우를 구별한다.
 * Input은 클라이언트 픽셀을 저장하고 메뉴는 UI 좌표로 바꾼 복사본을 사용한다.
 */
struct FPointer
{
    float X = -10000, Y = -10000;
    float StartX = -10000, StartY = -10000;
    float LastX = -10000, LastY = -10000;
    bool bHeld = false;
    bool bPressed = false;
    bool bClicked = false;
};

/**
 * Input 클래스
 *
 * 게임에서 사용하는 키보드와 마우스 입력 상태를 관리한다.
 *
 * 주요 역할
 * - 현재 눌려 있는 키 상태 관리
 * - 이번 프레임에 눌린 키 감지
 * - 이번 프레임에 해제된 키 감지
 * - 키보드 자동 반복 입력 방지
 * - 윈도우 포커스 상실 시 입력 상태 초기화
 */
class Input
{
public:
    Input() = default;
    ~Input() = default;

    // 입력 상태 관리 객체 복사 방지
    Input(const Input&) = delete;
    Input& operator=(const Input&) = delete;

    // 새로운 프레임 시작 시 일회성 입력 상태 초기화
    void BeginFrame();

    // 키가 눌렸을 때 호출
    void OnKeyDown(std::size_t Key);

    // 키가 해제되었을 때 호출
    void OnKeyUp(std::size_t Key);

    void MovePointer(int X, int Y);
    void PressPointer(int X, int Y);
    void ReleasePointer(int X, int Y);
    void CancelPointer();
    bool IsDragging() const { return Pointer.bHeld; }
    FPointer GetPointer(float Width, float Height) const;
    void LoseFocus();
    bool ConsumeFocusLoss();

    // 모든 키 입력 상태 초기화
    void Reset();

    // 현재 키가 눌려 있는지 확인
    bool IsKeyDown(std::size_t Key) const;

    // 이번 프레임에 키가 눌렸는지 확인
    bool IsKeyPressed(std::size_t Key) const;

    // 이번 프레임에 키가 해제되었는지 확인
    bool IsKeyReleased(std::size_t Key) const;

private:
    // 관리할 가상 키 코드의 개수
    static constexpr std::size_t KeyCount = 256;

    FPointer Pointer;
    bool bLostFocus = false;

    // 현재 눌려 있는 키
    std::bitset<KeyCount> KeysDown;

    // 이번 프레임에 눌린 키
    std::bitset<KeyCount> KeysPressed;

    // 이번 프레임에 해제된 키
    std::bitset<KeyCount> KeysReleased;
};