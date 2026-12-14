#pragma once

#include <bitset>
#include <cstddef>

/**
 * Input 클래스
 *
 * 게임에서 사용하는 키보드 입력 상태를 관리한다.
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
    void OnKeyDown(std::size_t key);

    // 키가 해제되었을 때 호출
    void OnKeyUp(std::size_t key);

    // 모든 키 입력 상태 초기화
    void Reset();

    // 현재 키가 눌려 있는지 확인
    bool IsKeyDown(std::size_t key) const;

    // 이번 프레임에 키가 눌렸는지 확인
    bool IsKeyPressed(std::size_t key) const;

    // 이번 프레임에 키가 해제되었는지 확인
    bool IsKeyReleased(std::size_t key) const;

private:
    // 관리할 가상 키 코드의 개수
    static constexpr std::size_t KeyCount = 256;

    // 현재 눌려 있는 키
    std::bitset<KeyCount> keysDown;

    // 이번 프레임에 눌린 키
    std::bitset<KeyCount> keysPressed;

    // 이번 프레임에 해제된 키
    std::bitset<KeyCount> keysReleased;
};