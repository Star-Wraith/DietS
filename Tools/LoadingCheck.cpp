// 게임과 별도로 빌드하는 CPU 로딩 검사. 인수는 실제 아틀라스 PNG 경로다.
#include "../DietSurvivor/Core/TaskPool.h"
#include "../DietSurvivor/Graphics/Texture.h"
#include "../DietSurvivor/Graphics/SpriteAtlas.h"
#include <atomic>
#include <cstdio>
#include <string>

#define CHECK(Test) do { if (!(Test)) { std::printf("FAIL %d: %s\n", __LINE__, #Test); return 1; } } while (false)

int wmain(int Argc, wchar_t** Argv)
{
    CHECK(Argc == 2);
    const std::wstring File = Argv[1];
    const auto Main = std::this_thread::get_id();
    {
        TTaskPool<FDecodedImage> Pool(2);
        CHECK(!Pool.TryTakeCompleted().valid());
        for (int I = 0; I < 4; ++I)
        {
            Pool.Submit([File, Main](std::stop_token Stop)
            {
                if (std::this_thread::get_id() == Main) throw std::logic_error("main thread");
                return Texture::DecodeAtlas(File.c_str(), Stop);
            });
        }
        Pool.Submit([File](std::stop_token Stop)
        {
            return Texture::DecodeAtlas((File + L".missing").c_str(), Stop);
        });
        Pool.Submit([](std::stop_token) -> FDecodedImage { throw std::runtime_error("worker"); });

        // 완료 순서는 자유다. 실패와 예외도 작업 하나에 결과 하나로 도착해야 한다.
        int Images = 0, Failures = 0, Exceptions = 0;
        std::vector<BYTE> Reference;
        for (int I = 0; I < 6; ++I)
        {
            CHECK(WaitForSingleObject(Pool.GetCompletionEvent(), 5000) == WAIT_OBJECT_0);
            auto Result = Pool.TryTakeCompleted();
            CHECK(Result.valid());
            try
            {
                auto Image = Result.get();
                if (FAILED(Image.Status))
                {
                    CHECK(Image.Pixels.empty());
                    ++Failures;
                    continue;
                }
                CHECK(Image.Width == SpriteAtlas::Width && Image.Height == SpriteAtlas::Height);
                CHECK(Image.Pixels.size() == Image.Width * Image.Height * 4);
                if (Images++ == 0) Reference = std::move(Image.Pixels);
                else CHECK(Reference == Image.Pixels);
            }
            catch (const std::runtime_error& Error)
            {
                CHECK(std::string(Error.what()) == "worker");
                ++Exceptions;
            }
        }
        CHECK(Images == 4 && Failures == 1 && Exceptions == 1);
        CHECK(WaitForSingleObject(Pool.GetCompletionEvent(), 0) == WAIT_TIMEOUT);
    }

    std::stop_source Cancel;
    Cancel.request_stop();
    CHECK(Texture::DecodeAtlas(File.c_str(), Cancel.get_token()).Status == HRESULT_FROM_WIN32(ERROR_CANCELLED));

    // 실행 중인 작업이 종료 신호를 받는지, 대기 중인 작업이 폐기되는지 검사한다.
    for (int I = 0; I < 100; ++I)
    {
        std::promise<void> Started;
        std::atomic<bool> Stopped = false, Unexpected = false;
        {
            TTaskPool<int> Pool(1);
            Pool.Submit([&](std::stop_token Stop)
            {
                Started.set_value();
                while (!Stop.stop_requested()) std::this_thread::yield();
                Stopped = true;
                return 0;
            });
            Pool.Submit([&](std::stop_token) { Unexpected = true; return 1; });
            CHECK(Started.get_future().wait_for(std::chrono::seconds(2)) == std::future_status::ready);
        }
        CHECK(Stopped && !Unexpected);
    }
    std::puts("PASS: WIC, two workers, failure, exception, event reset, cancellation, 100 shutdowns");
}
