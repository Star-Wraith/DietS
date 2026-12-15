#include "Input.h"

// 새로운 프레임 시작
void Input::BeginFrame()
{
    // 일회성 입력 상태만 초기화
    KeysPressed.reset();
    KeysReleased.reset();
}

// 키를 눌렀을 때 입력 상태 갱신
void Input::OnKeyDown(std::size_t Key)
{
    // 유효하지 않은 키 코드 검사
    if (Key >= KeyCount)
    {
        return;
    }

    // 이전까지 눌려 있지 않았던 키인지 확인
    if (!KeysDown.test(Key))
    {
        // 이번 프레임에 처음 눌린 키로 기록
        KeysPressed.set(Key);
    }

    // 현재 눌려 있는 상태로 변경
    KeysDown.set(Key);
}

// 키를 뗐을 때 입력 상태 갱신
void Input::OnKeyUp(std::size_t Key)
{
    // 유효하지 않은 키 코드 검사
    if (Key >= KeyCount)
    {
        return;
    }

    // 실제로 눌려 있던 키인지 확인
    if (KeysDown.test(Key))
    {
        // 이번 프레임에 해제된 키로 기록
        KeysReleased.set(Key);
    }

    // 현재 눌림 상태 해제
    KeysDown.reset(Key);
}

// 모든 입력 상태 초기화
void Input::Reset()
{
    KeysDown.reset();
    KeysPressed.reset();
    KeysReleased.reset();
}

// 현재 키가 눌려 있는지 확인
bool Input::IsKeyDown(std::size_t Key) const
{
    return Key < KeyCount &&
        KeysDown.test(Key);
}

// 이번 프레임에 키가 눌렸는지 확인
bool Input::IsKeyPressed(std::size_t Key) const
{
    return Key < KeyCount &&
        KeysPressed.test(Key);
}

// 이번 프레임에 키가 해제되었는지 확인
bool Input::IsKeyReleased(std::size_t Key) const
{
    return Key < KeyCount &&
        KeysReleased.test(Key);
}