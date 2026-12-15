#pragma once

#include <vector>
#include <cstddef>
#include <cassert>

/**
 * FObjectPoolStats 구조체
 *
 * 오브젝트 풀의 사용 통계를 관리한다.
 * 객체 획득, 재사용 및 최대 동시 사용량을 기록한다.
 */
struct FObjectPoolStats
{
    // 누적 객체 획득 성공 횟수
    std::size_t AcquireCount = 0;

    // 누적 객체 재사용 횟수
    std::size_t ReuseCount = 0;

    // 최대 동시 활성 객체 개수
    std::size_t PeakActiveCount = 0;

    // 객체 획득 실패 횟수
    std::size_t FailedAcquireCount = 0;
};

/**
 * TObjectPool 클래스
 *
 * 게임 오브젝트를 미리 생성하고 재사용하는
 * 공통 템플릿 기반 오브젝트 풀.
 *
 * 주요 역할
 * - 객체 메모리 사전 확보 및 생성
 * - Free List 기반 객체 획득
 * - Swap and Pop 기반 객체 반환
 * - 활성 객체 인덱스 관리
 * - 활성 객체 개수의 O(1) 조회
 *
 * 사용 조건
 * - 기본 생성이 가능한 타입
 * - Despawn() 함수를 제공하는 타입
 * - 획득 후 Spawn 또는 Launch를 통해 상태 초기화
 */
template<typename T>
class TObjectPool
{
public:
    TObjectPool() = default;
    ~TObjectPool() = default;

    // 오브젝트 풀 복사 방지
    TObjectPool(const TObjectPool&) = delete;

    TObjectPool& operator=(
        const TObjectPool&
        ) = delete;

    // 오브젝트 풀 초기화
    void Initialize(std::size_t Capacity)
    {
        // 오브젝트 풀 통계 초기화
        Stats = FObjectPoolStats{};

        // 기존 데이터 초기화
        Objects.clear();
        FreeIndices.clear();
        ActiveIndices.clear();

        // 실제 객체 사전 생성
        Objects.resize(Capacity);

        // 인덱스 배열의 메모리 공간 확보
        FreeIndices.reserve(Capacity);
        ActiveIndices.reserve(Capacity);

        // 사용 가능한 객체 인덱스를 역순으로 저장
        for (std::size_t Index = Capacity;
            Index > 0;
            --Index)
        {
            FreeIndices.push_back(Index - 1);
        }
    }

    // 사용 가능한 객체 획득
    T* Acquire()
    {
        // 여유 객체 확인
        if (FreeIndices.empty())
        {
            // 객체 획득 실패 횟수 증가
            ++Stats.FailedAcquireCount;

            return nullptr;
        }

        // 사용 가능한 객체 인덱스 획득
        const std::size_t ObjectIndex =
            FreeIndices.back();

        // 비활성 인덱스 목록에서 제거
        FreeIndices.pop_back();

        // 활성 인덱스 목록에 추가
        ActiveIndices.push_back(ObjectIndex);

        // 누적 객체 획득 횟수 증가
        ++Stats.AcquireCount;

        // 현재 활성 객체 개수
        const std::size_t ActiveCount =
            ActiveIndices.size();

        // 최대 동시 사용량을 갱신한 경우
        if (ActiveCount > Stats.PeakActiveCount)
        {
            Stats.PeakActiveCount = ActiveCount;
        }
        else
        {
            // 이전에 반환된 객체 재사용
            ++Stats.ReuseCount;
        }

        return &Objects[ObjectIndex];
    }

    // 활성 목록의 지정된 위치에 있는 객체 반환
    void ReleaseAt(std::size_t ActiveIndex)
    {
        // 유효한 활성 인덱스인지 검사
        assert(ActiveIndex < ActiveIndices.size());

        if (ActiveIndex >= ActiveIndices.size())
        {
            return;
        }

        // 실제 객체 인덱스 획득
        const std::size_t ObjectIndex =
            ActiveIndices[ActiveIndex];

        // 객체 비활성화
        Objects[ObjectIndex].Despawn();

        // 마지막 활성 인덱스로 빈자리 대체
        ActiveIndices[ActiveIndex] =
            ActiveIndices.back();

        // 마지막 활성 인덱스 제거
        ActiveIndices.pop_back();

        // 비활성 인덱스 목록에 반환
        FreeIndices.push_back(ObjectIndex);
    }

    // 활성 객체 참조 반환 (수정 가능)
    T& GetActiveObject(std::size_t ActiveIndex)
    {
        assert(ActiveIndex < ActiveIndices.size());

        return Objects[ActiveIndices[ActiveIndex]];
    }

    // 활성 객체 참조 반환 (읽기 전용)
    const T& GetActiveObject(
        std::size_t ActiveIndex) const
    {
        assert(ActiveIndex < ActiveIndices.size());

        return Objects[ActiveIndices[ActiveIndex]];
    }

    // 현재 활성 목록에 등록된 객체 개수 반환
    std::size_t GetActiveCount() const
    {
        return ActiveIndices.size();
    }

    // 현재 사용 가능한 객체 개수 반환
    std::size_t GetFreeCount() const
    {
        return FreeIndices.size();
    }

    // 전체 객체 개수 반환
    std::size_t GetCapacity() const
    {
        return Objects.size();
    }

    // 모든 객체가 사용 중인지 확인
    bool IsFull() const
    {
        return FreeIndices.empty();
    }

    // 모든 활성 객체를 풀에 반환
    void ReleaseAll()
    {
        while (!ActiveIndices.empty())
        {
            ReleaseAt(ActiveIndices.size() - 1);
        }
    }

    // 오브젝트 풀 사용 통계 반환
    const FObjectPoolStats& GetStats() const
    {
        return Stats;
    }

private:
    // 실제 객체 저장 공간
    std::vector<T> Objects;

    // 사용 가능한 객체의 인덱스 목록
    std::vector<std::size_t> FreeIndices;

    // 현재 사용 중인 객체의 인덱스 목록
    std::vector<std::size_t> ActiveIndices;

    // 오브젝트 풀 사용 통계
    FObjectPoolStats Stats;
};