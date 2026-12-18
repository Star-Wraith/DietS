#pragma once

#include <Windows.h>
#include <xaudio2.h>
#include <wrl/client.h>
#include <array>
#include <vector>

/**
 * ECue 열거형
 *
 * 효과음의 종류를 구분한다. 같은 종류의 동시 요청은 한 채널로 합치고
 * 다른 종류의 소리는 배경 음악 위에 독립적으로 재생한다.
 */
enum class ECue : std::size_t { Fire, Hit, Pickup, Upgrade, Victory, Defeat, Hover, Click, Warning, Chest, Evolve, RollReady, Break, Typhoon, Count };

/**
 * EMusicScene 열거형
 *
 * 메뉴와 전투에서 재생할 곡을 구분한다. 결과 화면에서는 두 곡 모두 멈춘다.
 */
enum class EMusicScene { Menu, Stage, Boss, Result };

/**
 * Audio 클래스
 *
 * 시작할 때 음표로부터 PCM 샘플을 만들고 XAudio2로 재생한다.
 * 음성 채널이 샘플을 참조하므로 채널을 먼저 파괴한 후 샘플 메모리를 해제한다.
 * 오디오 장치를 열 수 없는 환경에서도 게임은 무음으로 계속 실행한다.
 */
class Audio
{
public:
    Audio() = default;
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    bool Initialize();
    void SetOptions(int MusicPercent, int EffectsPercent);
    void SetMusicScene(EMusicScene Scene);
    void SetPaused(bool bPaused);
    void Play(ECue Cue);
    void StopEffects();

private:
    /**
     * FTrack 구조체
     *
     * 한 음원의 모노 샘플 배열과 이 배열을 읽는 XAudio2 음성 채널을 묶는다.
     * 재생 중에는 배열을 변경하지 않는다.
     */
    struct FTrack
    {
        std::vector<short> Samples;
        IXAudio2SourceVoice* Voice = nullptr;
    };

    void SyncMusic();
    static void Submit(FTrack& Track, bool bLoop);

    Microsoft::WRL::ComPtr<IXAudio2> Engine;
    IXAudio2MasteringVoice* Master = nullptr;
    FTrack MenuMusic;
    FTrack StageMusic;
    FTrack BossMusic;
    std::array<FTrack, static_cast<std::size_t>(ECue::Count)> Sounds;
    bool bReady = false;
    int MusicVolume = 50;
    int EffectsVolume = 70;
    EMusicScene MusicScene = EMusicScene::Menu;
    bool bSuspended = false;
};
