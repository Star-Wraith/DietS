#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace Ranking
{
    inline constexpr unsigned short Port = 39215;
    inline constexpr int TopCount = 8;

    /// 한 판의 결과만 전송한다. 슬롯 번호, 보유 골드와 설정은 네트워크에 노출하지 않는다.
    struct FRun
    {
        std::wstring Name;
        bool bWon = false;
        int Seconds = 0;
        int Kills = 0;
    };

    /// TCP 연결 하나에 요청 하나와 응답 하나를 주고받는다.
    enum class EMessage : std::uint8_t { Submit = 1, Query = 2, Board = 3 };

    /// 난이도별 요청 또는 응답. 등록은 한 건, 조회는 0건, 응답은 최대 8건이다.
    struct FPacket
    {
        EMessage Type;
        int Difficulty;
        std::vector<FRun> Runs;
    };
}
