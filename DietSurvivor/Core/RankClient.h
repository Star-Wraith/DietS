#pragma once

#include "RankProtocol.h"
#include "TaskPool.h"
#include <memory>

/// 게임 화면에서 표시할 현재 요청의 상태다. 응답을 받지 못해도 프로필 저장은 유지된다.
enum class ERankState { Idle, Waiting, Ready, Offline };

/// 게임은 등록과 조회를 순서대로 요청하고 메인 스레드에서 완료된 결과만 읽는다.
/// 작업에는 기록의 복사본만 전달하므로 전투 재시작이나 슬롯 변경과 무관하게 처리할 수 있다.
class RankClient
{
public:
    void Submit(int Difficulty, Ranking::FRun Run);
    void Query(int Difficulty);
    void Poll();
    ERankState GetState() const { return State; }
    const auto& GetRows() const { return Rows; }

private:
    void Queue(Ranking::FPacket Packet);
    ERankState State = ERankState::Idle;
    std::vector<Ranking::FRun> Rows;
    int Pending = 0;
    std::unique_ptr<TTaskPool<Ranking::FPacket>> Worker;
};
