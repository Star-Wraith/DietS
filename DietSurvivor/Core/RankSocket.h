#pragma once

#include <WinSock2.h>
#include "RankProtocol.h"
#include <chrono>
#include <stop_token>

namespace Ranking
{
    /// 소켓을 사용하기 전 초기화하고 마지막 소켓을 닫은 뒤 정리한다.
    class Winsock
    {
    public:
        Winsock();
        ~Winsock() { WSACleanup(); }
        Winsock(const Winsock&) = delete;
        Winsock& operator=(const Winsock&) = delete;
    };

    /// 연결 하나의 소유권과 전송 기한을 관리한다. 수신이 중간에 끊겨도 소켓이 닫힌다.
    class RankSocket
    {
    public:
        explicit RankSocket(SOCKET Handle = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
        ~RankSocket() { closesocket(Handle); }
        RankSocket(const RankSocket&) = delete;
        RankSocket& operator=(const RankSocket&) = delete;

        void Listen(unsigned short PortNumber);
        SOCKET Accept() const;
        void Connect(std::stop_token Stop);
        void Send(const FPacket& Packet, std::stop_token Stop);
        FPacket Receive(std::stop_token Stop);

    private:
        void Wait(bool bWrite, std::stop_token Stop) const;
        void Transfer(char* Data, int Size, bool bWrite, std::stop_token Stop);
        SOCKET Handle;
        std::chrono::steady_clock::time_point Deadline;
    };
}
