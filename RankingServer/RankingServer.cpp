#include "../DietSurvivor/Core/RankSocket.h"
#include <Windows.h>
#include <ShlObj.h>
#include <winsqlite/winsqlite3.h>
#include <atomic>
#include <filesystem>
#include <iostream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <thread>

#pragma comment(lib, "winsqlite3.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")

namespace
{
    using namespace Ranking;
    std::atomic_bool bClosing = false;

    BOOL WINAPI OnControl(DWORD Code)
    {
        if (Code != CTRL_C_EVENT && Code != CTRL_BREAK_EVENT) return FALSE;
        bClosing = true;
        return TRUE;
    }

    std::filesystem::path DefaultDatabase()
    {
        PWSTR Folder = nullptr;
        if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &Folder)))
            throw std::runtime_error("LocalAppData");
        std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> Owner(Folder, CoTaskMemFree);
        const auto Root = std::filesystem::path(Folder) / L"DietSurvivor";
        std::filesystem::create_directories(Root);
        return Root / L"Ranking.sqlite3";
    }

    /// 네트워크 대기는 각 작업 스레드가 맡고 하나의 SQLite 연결에 접근하는 구간만 직렬화한다.
    class RankStore
    {
    public:
        explicit RankStore(const std::filesystem::path& File)
        {
            sqlite3* Raw = nullptr;
            const int Code = sqlite3_open16(File.c_str(), &Raw);
            DB.reset(Raw);
            Check(Code);
            Check(sqlite3_busy_timeout(Raw, 250));
            Check(sqlite3_exec(Raw,
                "CREATE TABLE IF NOT EXISTS runs("
                "id INTEGER PRIMARY KEY, difficulty INTEGER NOT NULL, name TEXT NOT NULL,"
                "won INTEGER NOT NULL, seconds INTEGER NOT NULL, kills INTEGER NOT NULL);"
                "CREATE INDEX IF NOT EXISTS leaderboard ON runs("
                "difficulty, won DESC, (CASE WHEN won THEN seconds ELSE -seconds END), kills DESC, id);",
                nullptr, nullptr, nullptr));
        }

        FPacket Process(const FPacket& Request)
        {
            std::lock_guard Lock(Mutex);
            if (Request.Type == EMessage::Submit)
            {
                const auto& Run = Request.Runs.front();
                auto Insert = Prepare("INSERT INTO runs(difficulty,name,won,seconds,kills) VALUES(?,?,?,?,?)");
                Check(sqlite3_bind_int(Insert.get(), 1, Request.Difficulty));
                Check(sqlite3_bind_text16(Insert.get(), 2, Run.Name.c_str(), -1, SQLITE_TRANSIENT));
                Check(sqlite3_bind_int(Insert.get(), 3, Run.bWon));
                Check(sqlite3_bind_int(Insert.get(), 4, Run.Seconds));
                Check(sqlite3_bind_int(Insert.get(), 5, Run.Kills));
                Check(sqlite3_step(Insert.get()), SQLITE_DONE);
            }

            // 승리는 빠른 순, 패배는 오래 생존한 순이다. 동점은 처치 수, 등록 순으로 결정한다.
            auto Select = Prepare("SELECT name,won,seconds,kills FROM runs WHERE difficulty=? "
                "ORDER BY won DESC, CASE WHEN won THEN seconds ELSE -seconds END, kills DESC, id LIMIT ?");
            Check(sqlite3_bind_int(Select.get(), 1, Request.Difficulty));
            Check(sqlite3_bind_int(Select.get(), 2, TopCount));
            FPacket Reply{ EMessage::Board, Request.Difficulty, {} };
            for (;;)
            {
                const int Code = sqlite3_step(Select.get());
                if (Code == SQLITE_DONE) return Reply;
                Check(Code, SQLITE_ROW);
                const auto* Name = static_cast<const wchar_t*>(sqlite3_column_text16(Select.get(), 0));
                if (!Name) throw std::runtime_error("missing nickname");
                Reply.Runs.push_back({ Name, sqlite3_column_int(Select.get(), 1) != 0,
                    sqlite3_column_int(Select.get(), 2), sqlite3_column_int(Select.get(), 3) });
            }
        }

    private:
        using Statement = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

        void Check(int Code, int Expected = SQLITE_OK) const
        {
            if (Code != Expected) throw std::runtime_error(DB ? sqlite3_errmsg(DB.get()) : "open database");
        }

        Statement Prepare(const char* SQL)
        {
            sqlite3_stmt* Raw = nullptr;
            Check(sqlite3_prepare_v2(DB.get(), SQL, -1, &Raw, nullptr));
            return Statement(Raw, sqlite3_finalize);
        }

        std::unique_ptr<sqlite3, decltype(&sqlite3_close)> DB{ nullptr, sqlite3_close };
        std::mutex Mutex;
    };
}

int wmain(int Argc, wchar_t** Argv)
try
{
    // 별도 포트와 DB 파일은 자동 검사가 실제 랭킹을 변경하지 않도록 함께 지정한다.
    if (Argc != 1 && Argc != 3) throw std::runtime_error("RankingServer [port database]");
    const int Number = Argc == 3 ? _wtoi(Argv[1]) : Ranking::Port;
    if (Number < 1 || Number > 65535) throw std::runtime_error("port");
    Ranking::Winsock Network;
    Ranking::RankSocket Listener;
    Listener.Listen(static_cast<unsigned short>(Number));
    RankStore Store(Argc == 3 ? std::filesystem::path(Argv[2]) : DefaultDatabase());
    SetConsoleCtrlHandler(OnControl, TRUE);
    std::cout << "DietSurvivor ranking 127.0.0.1:" << Number << "   Ctrl+C to stop" << std::endl;

    // 네 개의 작업 스레드가 연결을 나눠 맡는다. 연결 수에 따라 스레드를 계속 생성하지 않는다.
    std::vector<std::jthread> Workers;
    for (int I = 0; I < 4; ++I)
        Workers.emplace_back([&](std::stop_token Stop)
        {
            while (!Stop.stop_requested() && !bClosing)
            {
                try
                {
                    const SOCKET Client = Listener.Accept();
                    if (Client == INVALID_SOCKET) continue;
                    Ranking::RankSocket Peer(Client);
                    const auto Request = Peer.Receive(Stop);
                    if (Request.Type == Ranking::EMessage::Board) continue;
                    Peer.Send(Store.Process(Request), Stop);
                }
                catch (const std::exception& Error)
                {
                    std::cerr << "Request failed: " << Error.what() << '\n';
                }
            }
        });
    for (auto& Worker : Workers) Worker.join();
    return 0;
}
catch (const std::exception& Error)
{
    std::cerr << Error.what() << '\n';
    return 1;
}
