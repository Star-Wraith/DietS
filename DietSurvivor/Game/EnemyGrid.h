#pragma once

#include "Collision.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <optional>

/// 여러 공격 경로의 시작과 끝을 모두 감싸는 월드 좌표 경계다.
struct FAttackBounds
{
    explicit FAttackBounds(const FCircle& Body)
        : Left(Body.X - Body.Radius), Top(Body.Y - Body.Radius),
          Right(Body.X + Body.Radius), Bottom(Body.Y + Body.Radius) {}

    void Include(const FCircle& Body)
    {
        Left = (std::min)(Left, Body.X - Body.Radius);
        Top = (std::min)(Top, Body.Y - Body.Radius);
        Right = (std::max)(Right, Body.X + Body.Radius);
        Bottom = (std::max)(Bottom, Body.Y + Body.Radius);
    }

    float Left, Top, Right, Bottom;
};

/// 한 프레임의 적 중심을 128px 격자에 연결한다. 먼 셀이 같은 버킷을 써도
/// 정확한 충돌 판정은 기존의 원 또는 이동 원 검사에서 수행한다.
template<std::size_t Capacity>
class TEnemyGrid
{
public:
    /// 활성 인덱스를 비트로 모아 순서를 보존한다. 앞에서 꺼내면 최초 명중의
    /// 동률 순서가 유지되고, 뒤에서 꺼내면 사망한 적의 자리를 안전하게 교체할 수 있다.
    struct FCandidates
    {
        static constexpr int WordCount = (Capacity + 63) / 64;
        std::array<std::uint64_t, WordCount> Words{};
        int First = 0;
        int Last = WordCount - 1;

        std::optional<std::size_t> PopFirst()
        {
            while (First <= Last && !Words[First]) ++First;
            if (First > Last) return {};
            auto& Word = Words[First];
            const int Bit = std::countr_zero(Word);
            Word &= Word - 1;
            return First * 64 + Bit;
        }

        std::optional<std::size_t> PopLast()
        {
            while (Last >= First && !Words[Last]) --Last;
            if (Last < First) return {};
            auto& Word = Words[Last];
            const int Bit = 63 - std::countl_zero(Word);
            Word &= ~(std::uint64_t{ 1 } << Bit);
            return Last * 64 + Bit;
        }
    };

    void Invalidate() { bReady = false; }
    bool IsReady() const { return bReady; }

    void Build(const auto& Pool)
    {
        Heads.fill(-1);
        MaxRadius = 0;
        for (std::size_t I = 0; I < Pool.GetActiveCount(); ++I)
        {
            const auto C = Pool.GetActiveObject(I).GetCollisionCircle();
            auto& Head = Heads[Bucket(Cell(C.X), Cell(C.Y))];
            MaxRadius = (std::max)(MaxRadius, C.Radius);
            Nodes[I] = { I, Head };
            NodeAt[I] = I;
            Head = static_cast<int>(I);
        }
        bReady = true;
    }

    void Remove(std::size_t Index, std::size_t Last)
    {
        if (!bReady) return;
        // 풀의 ReleaseAt은 마지막 활성 인덱스를 지운 자리로 옮긴다.
        // 연결 순서를 건드리지 않고 해당 노드의 활성 인덱스만 바꾼다.
        Nodes[NodeAt[Index]].Active = Capacity;
        if (Index != Last)
        {
            NodeAt[Index] = NodeAt[Last];
            Nodes[NodeAt[Index]].Active = Index;
        }
    }

    FCandidates Query(const FAttackBounds& Area) const
    {
        FCandidates Result;
        // 적의 중심이 공격 영역 밖이어도 가장자리가 닿을 수 있다.
        const int X0 = Cell(Area.Left - MaxRadius);
        const int Y0 = Cell(Area.Top - MaxRadius);
        const int X1 = (std::min)(Cell(Area.Right + MaxRadius), X0 + Side - 1);
        const int Y1 = (std::min)(Cell(Area.Bottom + MaxRadius), Y0 + Side - 1);
        for (int Y = Y0; Y <= Y1; ++Y)
            for (int X = X0; X <= X1; ++X)
                for (int N = Heads[Bucket(X, Y)]; N >= 0; N = Nodes[N].Next)
                {
                    const auto I = Nodes[N].Active;
                    if (I < Capacity) Result.Words[I / 64] |= std::uint64_t{ 1 } << (I % 64);
                }
        return Result;
    }

private:
    /// 같은 셀 안에서 다음 적을 찾는 링크와 현재 활성 인덱스를 분리한다.
    struct FNode
    {
        std::size_t Active;
        int Next;
    };

    static constexpr int Side = 32;
    static int Cell(float Value) { return static_cast<int>(std::floor(Value / 128.0f)); }
    static int Bucket(int X, int Y) { return (X & (Side - 1)) + Side * (Y & (Side - 1)); }

    std::array<int, Side * Side> Heads{};
    std::array<FNode, Capacity> Nodes{};
    std::array<std::size_t, Capacity> NodeAt{};
    float MaxRadius = 0;
    bool bReady = false;
};
