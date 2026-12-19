#pragma once

#include <Windows.h>
#include <wrl/wrappers/corewrappers.h>
#include <condition_variable>
#include <future>
#include <list>
#include <mutex>
#include <stdexcept>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

/// 작업 스레드는 대기 큐에서 작업을 꺼내 실행하고 결과를 완료 큐에 옮긴다.
/// 소유 스레드는 완료 이벤트를 윈도우 메시지와 함께 기다리고 결과를 직접 소비한다.
template<typename TResult>
class TTaskPool
{
public:
    explicit TTaskPool(std::size_t WorkerCount)
        : CompletedEvent(CreateEventW(nullptr, TRUE, FALSE, nullptr))
    {
        if (!CompletedEvent.IsValid())
            throw std::system_error(static_cast<int>(GetLastError()), std::system_category());
        if (!WorkerCount) throw std::invalid_argument("WorkerCount");
        Workers.reserve(WorkerCount);
        for (std::size_t I = 0; I < WorkerCount; ++I)
            Workers.emplace_back([this](std::stop_token Stop) { RunWorker(Stop); });
    }

    TTaskPool(const TTaskPool&) = delete;
    TTaskPool& operator=(const TTaskPool&) = delete;

    ~TTaskPool()
    {
        // 새 작업 시작을 막고 실행 중인 작업에는 협력적 취소를 요청한다.
        {
            std::lock_guard Lock(Mutex);
            bStopping = true;
        }
        for (auto& Worker : Workers) Worker.request_stop();
        Workers.clear(); // jthread가 합류한 뒤에만 큐와 이벤트가 파괴된다.
    }

    void Submit(auto Work)
    {
        {
            std::lock_guard Lock(Mutex);
            Pending.emplace_back(std::move(Work));
        }
        Wake.notify_one();
    }

    HANDLE GetCompletionEvent() const { return CompletedEvent.Get(); }

    // 비어 있으면 무효 future를 반환한다. get()은 잠금 밖에서 호출한다.
    std::future<TResult> TryTakeCompleted()
    {
        std::lock_guard Lock(Mutex);
        if (Completed.empty()) return {};
        auto Result = Completed.front().get_future();
        Completed.pop_front();
        if (Completed.empty()) ResetEvent(CompletedEvent.Get());
        return Result;
    }

private:
    using FTask = std::packaged_task<TResult(std::stop_token)>;

    void RunWorker(std::stop_token Stop)
    {
        std::list<FTask> Active;
        while (!Stop.stop_requested())
        {
            {
                std::unique_lock Lock(Mutex);
                Wake.wait(Lock, Stop, [this] { return bStopping || !Pending.empty(); });
                if (bStopping || Stop.stop_requested()) return;
                Active.splice(Active.end(), Pending, Pending.begin());
            }

            // 파일 I/O 중에는 잠금을 잡지 않는다. 예외도 future를 통해 메인 스레드로 전달된다.
            Active.front()(Stop);

            std::lock_guard Lock(Mutex);
            if (bStopping || Stop.stop_requested()) return;
            Completed.splice(Completed.end(), Active);
            SetEvent(CompletedEvent.Get());
        }
    }

    std::mutex Mutex;
    std::condition_variable_any Wake;
    bool bStopping = false;
    std::list<FTask> Pending;
    std::list<FTask> Completed;
    Microsoft::WRL::Wrappers::Event CompletedEvent;
    // 생성 중 일부 스레드만 시작한 경우에도 큐보다 먼저 소멸해야 한다.
    std::vector<std::jthread> Workers;
};
