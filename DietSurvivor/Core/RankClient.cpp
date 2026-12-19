#include "RankSocket.h"
#include "RankClient.h"

void RankClient::Submit(int Difficulty, Ranking::FRun Run)
{
    Queue({ Ranking::EMessage::Submit, Difficulty, { std::move(Run) } });
}

void RankClient::Query(int Difficulty)
{
    Queue({ Ranking::EMessage::Query, Difficulty, {} });
}

void RankClient::Queue(Ranking::FPacket Packet)
{
    Rows.clear();
    State = ERankState::Offline;
    // 연결이 느릴 때 반복 입력으로 대기열이 계속 늘어나지 않게 한다.
    if (Pending >= 4) return;
    try
    {
        if (!Worker) Worker = std::make_unique<TTaskPool<Ranking::FPacket>>(1);
        Worker->Submit([Request = std::move(Packet)](std::stop_token Stop)
        {
            Ranking::Winsock Network;
            Ranking::RankSocket Peer;
            Peer.Connect(Stop);
            Peer.Send(Request, Stop);
            auto Reply = Peer.Receive(Stop);
            if (Reply.Type != Ranking::EMessage::Board || Reply.Difficulty != Request.Difficulty)
                throw std::runtime_error("unexpected ranking reply");
            return Reply;
        });
        ++Pending;
        State = ERankState::Waiting;
    }
    catch (const std::exception&)
    {
        // 작업 스레드를 만들지 못한 환경에서도 로컬 게임을 계속한다.
    }
}

void RankClient::Poll()
{
    while (Pending > 0)
    {
        auto Result = Worker->TryTakeCompleted();
        if (!Result.valid()) return;
        --Pending;
        // 작업 스레드가 하나라 완료 순서가 요청 순서와 같다. 마지막 화면의 응답만 반영한다.
        if (Pending || State != ERankState::Waiting) continue;
        try
        {
            Rows = Result.get().Runs;
            State = ERankState::Ready;
        }
        catch (const std::exception&)
        {
            State = ERankState::Offline;
        }
    }
}
