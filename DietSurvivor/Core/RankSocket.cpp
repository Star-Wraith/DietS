#include "RankSocket.h"
#include <array>
#include <stdexcept>

#pragma comment(lib, "Ws2_32.lib")

namespace Ranking
{
    namespace
    {
        using Clock = std::chrono::steady_clock;

        sockaddr_in LocalAddress(unsigned short PortNumber)
        {
            sockaddr_in Address{};
            Address.sin_family = AF_INET;
            Address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
            Address.sin_port = htons(PortNumber);
            return Address;
        }

        void Check(bool bValid)
        {
            if (!bValid) throw std::runtime_error("invalid ranking packet");
        }

        // 구조체 배치나 CPU의 바이트 순서에 의존하지 않도록 큰 바이트부터 기록한다.
        void Put(std::vector<char>& Data, int Value, int Width = 1)
        {
            for (int I = Width - 1; I >= 0; --I)
                Data.push_back(static_cast<char>((Value >> (I * 8)) & 255));
        }

        void Validate(const FPacket& P)
        {
            Check(P.Difficulty >= 0 && P.Difficulty <= 2);
            Check((P.Type == EMessage::Submit && P.Runs.size() == 1)
                || (P.Type == EMessage::Query && P.Runs.empty())
                || (P.Type == EMessage::Board && P.Runs.size() <= TopCount));
            for (const auto& Run : P.Runs)
            {
                Check(Run.Seconds >= 0 && Run.Seconds <= 86400 && Run.Kills >= 0 && Run.Kills <= 10000000);
                Check(!Run.Name.empty() && Run.Name.size() <= 10);
                for (const auto C : Run.Name)
                    Check((C >= L'A' && C <= L'Z') || (C >= L'a' && C <= L'z') || (C >= L'0' && C <= L'9')
                        || (C >= 0xAC00 && C <= 0xD7A3) || (C >= 0x3131 && C <= 0x3163));
            }
        }
    }

    Winsock::Winsock()
    {
        WSADATA Data{};
        if (WSAStartup(MAKEWORD(2, 2), &Data) != 0) throw std::runtime_error("WSAStartup");
    }

    RankSocket::RankSocket(SOCKET InHandle)
        : Handle(InHandle), Deadline(Clock::now() + std::chrono::milliseconds(1500))
    {
        if (Handle == INVALID_SOCKET) throw std::runtime_error("socket");
        u_long Mode = 1;
        if (ioctlsocket(Handle, FIONBIO, &Mode) != 0)
        {
            closesocket(Handle);
            throw std::runtime_error("nonblocking socket");
        }
    }

    void RankSocket::Listen(unsigned short PortNumber)
    {
        const auto Address = LocalAddress(PortNumber);
        const BOOL Exclusive = TRUE;
        if (setsockopt(Handle, SOL_SOCKET, SO_EXCLUSIVEADDRUSE,
                reinterpret_cast<const char*>(&Exclusive), sizeof(Exclusive)) != 0
            || bind(Handle, reinterpret_cast<const sockaddr*>(&Address), sizeof(Address)) != 0
            || listen(Handle, 16) != 0) throw std::runtime_error("cannot listen on loopback");
    }

    SOCKET RankSocket::Accept() const
    {
        fd_set Read{};
        FD_SET(Handle, &Read);
        timeval Timeout{ 0, 100000 };
        const int Ready = select(0, &Read, nullptr, nullptr, &Timeout);
        if (Ready < 0) throw std::runtime_error("listener select");
        return Ready ? accept(Handle, nullptr, nullptr) : INVALID_SOCKET;
    }

    // 전체 요청에 하나의 기한을 사용한다. 한 바이트씩 늦게 와도 대기 기한을 연장하지 않는다.
    void RankSocket::Wait(bool bWrite, std::stop_token Stop) const
    {
        while (!Stop.stop_requested() && Clock::now() < Deadline)
        {
            fd_set Ready{}, Errors{};
            FD_SET(Handle, &Ready);
            FD_SET(Handle, &Errors);
            timeval Timeout{ 0, 50000 };
            const int Result = select(0, bWrite ? nullptr : &Ready, bWrite ? &Ready : nullptr, &Errors, &Timeout);
            if (Result < 0 || FD_ISSET(Handle, &Errors)) throw std::runtime_error("connection failed");
            if (Result > 0) return;
        }
        throw std::runtime_error("timeout or cancelled");
    }

    void RankSocket::Connect(std::stop_token Stop)
    {
        const auto Address = LocalAddress(Port);
        if (connect(Handle, reinterpret_cast<const sockaddr*>(&Address), sizeof(Address)) == 0) return;
        if (WSAGetLastError() != WSAEWOULDBLOCK) throw std::runtime_error("connect");
        Wait(true, Stop);
        int Error = 0, Size = sizeof(Error);
        if (getsockopt(Handle, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&Error), &Size) || Error)
            throw std::runtime_error("connect failed");
    }

    void RankSocket::Transfer(char* Data, int Size, bool bWrite, std::stop_token Stop)
    {
        while (Size > 0)
        {
            Wait(bWrite, Stop);
            const int Done = bWrite ? send(Handle, Data, Size, 0) : recv(Handle, Data, Size, 0);
            if (Done == SOCKET_ERROR && WSAGetLastError() == WSAEWOULDBLOCK) continue;
            if (Done <= 0) throw std::runtime_error("peer closed");
            Data += Done;
            Size -= Done;
        }
    }

    void RankSocket::Send(const FPacket& P, std::stop_token Stop)
    {
        Validate(P);
        // DS, 버전, 종류, 본문 길이(2바이트). 본문은 난이도와 행 개수로 시작한다.
        std::vector<char> Data{ 'D', 'S', 1, static_cast<char>(P.Type), 0, 0 };
        Put(Data, P.Difficulty);
        Put(Data, static_cast<int>(P.Runs.size()));
        for (const auto& Run : P.Runs)
        {
            Put(Data, Run.bWon);
            Put(Data, Run.Seconds, 4);
            Put(Data, Run.Kills, 4);
            Put(Data, static_cast<int>(Run.Name.size()));
            for (wchar_t C : Run.Name) Put(Data, C, 2);
        }
        const auto Length = Data.size() - 6;
        Data[4] = static_cast<char>(Length >> 8);
        Data[5] = static_cast<char>(Length & 255);
        Transfer(Data.data(), static_cast<int>(Data.size()), true, Stop);
    }

    FPacket RankSocket::Receive(std::stop_token Stop)
    {
        unsigned char Header[6]{};
        Transfer(reinterpret_cast<char*>(Header), 6, false, Stop);
        Check(Header[0] == 'D' && Header[1] == 'S' && Header[2] == 1);
        const int Size = Header[4] * 256 + Header[5];
        std::array<unsigned char, 2 + TopCount * 30> Body{};
        Check(Size >= 2 && Size <= static_cast<int>(Body.size()));
        Transfer(reinterpret_cast<char*>(Body.data()), Size, false, Stop);
        int Pos = 0;
        auto Get = [&](int Width = 1)
        {
            Check(Pos + Width <= Size);
            unsigned int Value = 0;
            while (Width-- > 0) Value = (Value << 8) | Body[Pos++];
            Check(Value <= INT_MAX);
            return static_cast<int>(Value);
        };
        FPacket P{ static_cast<EMessage>(Header[3]), Get(), {} };
        const int Count = Get();
        Check(Count <= TopCount);
        for (int I = 0; I < Count; ++I)
        {
            const int Win = Get();
            Check(Win <= 1);
            FRun Run{ {}, Win != 0, Get(4), Get(4) };
            const int Length = Get();
            Check(Length <= 10);
            for (int J = 0; J < Length; ++J) Run.Name.push_back(static_cast<wchar_t>(Get(2)));
            P.Runs.push_back(std::move(Run));
        }
        Check(Pos == Size);
        Validate(P);
        return P;
    }
}
