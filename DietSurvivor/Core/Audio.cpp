#include "Audio.h"

#include <algorithm>
#include <cmath>
#include <numbers>

#pragma comment(lib, "xaudio2.lib")

namespace
{
    constexpr int Rate = 24000;
    constexpr int Beat = Rate / 2;

    // 반음 12개마다 주파수가 두 배가 된다. 짧은 어택과 감쇠로 음 경계의 잡음을 줄인다.
    void Note(std::vector<short>& Samples, int Start, int Length, int Pitch, float Volume)
    {
        if (Pitch == 0) return;
        const float Frequency = 440.0f * std::exp2((Pitch - 69) / 12.0f);
        const float Step = 2.0f * std::numbers::pi_v<float> * Frequency / Rate;
        for (int I = 0; I < Length; ++I)
        {
            const float Envelope = (std::min)(1.0f, I / 96.0f) * (1.0f - I / static_cast<float>(Length));
            const float Phase = I * Step;
            const float Wave = std::sin(Phase) + 0.22f * std::sin(3.0f * Phase);
            Samples[Start + I] += static_cast<short>(Volume * Wave * Envelope);
        }
    }

    // 메뉴는 96 BPM, 8마디다. 긴 선율 아래에서 화음을 한 음씩 번갈아 연주한다.
    void ComposeMenu(std::vector<short>& Music)
    {
        constexpr int Eighth = Rate * 60 / (96 * 2);
        constexpr int Bass[] = { 41, 40, 38, 45, 46, 45, 43, 36 };
        constexpr int Chords[][4] = {
            { 57, 60, 64, 65 }, { 55, 60, 62, 64 }, { 53, 57, 60, 65 }, { 55, 57, 60, 64 },
            { 53, 58, 62, 65 }, { 53, 57, 60, 65 }, { 55, 58, 62, 65 }, { 55, 58, 60, 64 }
        };
        constexpr int Pattern[] = { 0, 1, 2, 1, 3, 2, 1, 2 };
        // 0은 앞 음을 한 칸 더 유지한다. 마디 끝에서는 소리를 감쇠해 루프 경계를 맞춘다.
        constexpr int Melody[][8] = {
            { 69, 0, 72, 0, 76, 0, 74, 72 }, { 67, 0, 0, 69, 72, 0, 0, 0 },
            { 65, 0, 69, 0, 72, 0, 74, 76 }, { 72, 0, 0, 69, 67, 0, 0, 0 },
            { 70, 0, 74, 0, 77, 0, 76, 74 }, { 72, 0, 0, 69, 65, 0, 0, 0 },
            { 67, 0, 70, 0, 74, 0, 72, 70 }, { 67, 0, 64, 0, 67, 0, 0, 0 }
        };
        Music.resize(64 * Eighth);
        for (int Bar = 0; Bar < 8; ++Bar)
        {
            const int Start = Bar * 8 * Eighth;
            Note(Music, Start, 4 * Eighth, Bass[Bar], 1900);
            Note(Music, Start + 4 * Eighth, 4 * Eighth, Bass[Bar] + 12, 1200);
            for (int I = 0; I < 8; ++I)
            {
                const int At = Start + I * Eighth;
                Note(Music, At, Eighth, Chords[Bar][Pattern[I]], 850);
                const int Pitch = Melody[Bar][I];
                if (!Pitch) continue;
                int Length = 1;
                while (I + Length < 8 && !Melody[Bar][I + Length]) ++Length;
                Note(Music, At, Length * Eighth, Pitch, 2000);
                Note(Music, At, Eighth / 2, Pitch + 12, 450);
            }
        }
    }

    // 보스전은 150 BPM의 저음 반복구 위에 단조 선율을 겹친다.
    void ComposeBoss(std::vector<short>& Music)
    {
        constexpr int Unit = Rate / 5;
        constexpr int Roots[] = { 45, 41, 43, 40, 45, 48, 41, 40 };
        constexpr int Riff[] = { 12, 19, 24, 19, 15, 24, 19, 15 };
        Music.resize(64 * Unit);
        for (int I = 0; I < 64; ++I)
        {
            const int Root = Roots[I / 8];
            const int Pitch = Riff[I % 8] + ((I / 8 == 3 || I / 8 == 7) && Riff[I % 8] == 15 ? 1 : 0);
            Note(Music, I * Unit, Unit, Root - (I % 2 ? 0 : 12), 2400);
            Note(Music, I * Unit, Unit, Root + Pitch, 1600);
            if (I % 4 == 0) Note(Music, I * Unit, 3 * Unit, Root + 31, 850);
        }
    }

    // 120 BPM, 8마디. 멜로디 아래에 베이스와 엇박 화음을 같은 버퍼에 섞어 반복한다.
    void ComposeStage(std::vector<short>& Music)
    {
        constexpr int Bass[] = { 48, 43, 45, 41, 48, 45, 41, 43 };
        constexpr int Lead[] = {
            76, 0, 79, 81, 79, 76, 74, 0,   71, 74, 79, 0, 74, 0, 71, 74,
            72, 76, 81, 0, 79, 76, 72, 0,   69, 72, 77, 76, 72, 0, 69, 0,
            76, 79, 84, 0, 83, 79, 76, 0,   81, 79, 76, 72, 76, 0, 72, 0,
            77, 0, 76, 72, 69, 72, 76, 77,  79, 0, 74, 71, 74, 0, 79, 0
        };
        Music.resize(32 * Beat);
        for (int I = 0; I < 64; ++I)
        {
            const int Start = I * Beat / 2;
            const int Root = Bass[I / 8];
            Note(Music, Start, Beat / 2, Lead[I], 1800);
            if (I % 2 == 0)
            {
                Note(Music, Start, Beat, Root - (I % 4 ? 5 : 12), 2300);
            }
            else
            {
                Note(Music, Start, Beat / 4, Root + 12, 1100);
                Note(Music, Start, Beat / 4, Root + 19, 800);
            }
        }
    }
}

Audio::~Audio()
{
    for (auto& Track : Sounds)
        if (Track.Voice) Track.Voice->DestroyVoice();
    if (MenuMusic.Voice) MenuMusic.Voice->DestroyVoice();
    if (BossMusic.Voice) BossMusic.Voice->DestroyVoice();
    if (StageMusic.Voice) StageMusic.Voice->DestroyVoice();
    if (Master) Master->DestroyVoice();
}

bool Audio::Initialize()
{
    if (FAILED(XAudio2Create(Engine.GetAddressOf())) || FAILED(Engine->CreateMasteringVoice(&Master)))
        return false;

    const WAVEFORMATEX Format{ WAVE_FORMAT_PCM, 1, Rate, Rate * 2, 2, 16, 0 };
    if (FAILED(Engine->CreateSourceVoice(&MenuMusic.Voice, &Format)) ||
        FAILED(Engine->CreateSourceVoice(&BossMusic.Voice, &Format)) ||
        FAILED(Engine->CreateSourceVoice(&StageMusic.Voice, &Format))) return false;
    ComposeMenu(MenuMusic.Samples);
    ComposeStage(StageMusic.Samples);
    ComposeBoss(BossMusic.Samples);

    // 순서대로 발사, 명중, 수거, 강화, 승리, 패배를 표현하는 짧은 음형이다.
    const auto Build = [this](ECue Cue, int Length, std::initializer_list<int> Pitches)
    {
        auto& Samples = Sounds[static_cast<std::size_t>(Cue)].Samples;
        Samples.resize(Length * Pitches.size());
        int Offset = 0;
        for (int Pitch : Pitches)
        {
            Note(Samples, Offset, Length, Pitch, 3600);
            Offset += Length;
        }
    };
    Build(ECue::Fire, Rate / 32, { 76, 68 });
    Build(ECue::Hit, Rate / 24, { 53, 41 });
    Build(ECue::Pickup, Rate / 20, { 83, 88 });
    Build(ECue::Upgrade, Rate / 11, { 72, 76, 79, 84 });
    Build(ECue::Victory, Rate / 6, { 72, 76, 79, 84, 0, 79, 84, 88 });
    Build(ECue::Defeat, Rate / 5, { 64, 62, 60, 55, 48 });
    Build(ECue::Warning, Rate / 8, { 60, 54, 60, 54 });
    Build(ECue::Chest, Rate / 9, { 60, 64, 67, 72, 76, 79, 84 });
    Build(ECue::Evolve, Rate / 12, { 67, 72, 76, 79, 84, 88, 91, 96 });
    Build(ECue::RollReady, Rate / 28, { 79, 86 });
    Build(ECue::Break, Rate / 38, { 54, 39, 46, 32 });
    Build(ECue::Typhoon, Rate / 22, { 51, 58, 65, 70, 77, 82 });
    Build(ECue::Hover, Rate / 25, { 69 });
    Build(ECue::Click, Rate / 24, { 74, 81 });
    for (auto& Track : Sounds)
        if (FAILED(Engine->CreateSourceVoice(&Track.Voice, &Format))) return false;

    Submit(BossMusic, true);
    Submit(MenuMusic, true);
    Submit(StageMusic, true);
    bReady = true;
    SetOptions(MusicVolume, EffectsVolume);
    return true;
}

void Audio::Submit(FTrack& Track, bool bLoop)
{
    XAUDIO2_BUFFER Buffer{};
    Buffer.AudioBytes = static_cast<UINT32>(Track.Samples.size() * sizeof(short));
    Buffer.pAudioData = reinterpret_cast<const BYTE*>(Track.Samples.data());
    Buffer.LoopCount = bLoop ? XAUDIO2_LOOP_INFINITE : 0;
    Track.Voice->SubmitSourceBuffer(&Buffer);
}

void Audio::SyncMusic()
{
    if (!bReady) return;
    // 버퍼를 비우지 않아 설정 미리 듣기와 일시정지 후에도 각 곡이 이어진다.
    const bool bAudible = MusicVolume > 0 && !bSuspended;
    const bool bMenu = bAudible && MusicScene == EMusicScene::Menu;
    const bool bStage = bAudible && MusicScene == EMusicScene::Stage;
    const bool bBoss = bAudible && MusicScene == EMusicScene::Boss;
    if (!bBoss) BossMusic.Voice->Stop();
    if (!bMenu) MenuMusic.Voice->Stop();
    if (!bStage) StageMusic.Voice->Stop();
    if (bBoss) BossMusic.Voice->Start();
    if (bMenu) MenuMusic.Voice->Start();
    if (bStage) StageMusic.Voice->Start();
}

void Audio::SetOptions(int MusicPercent, int EffectsPercent)
{
    MusicVolume = std::clamp(MusicPercent, 0, 100);
    EffectsVolume = std::clamp(EffectsPercent, 0, 100);
    if (!bReady) return;
    BossMusic.Voice->SetVolume(MusicVolume / 100.0f);
    MenuMusic.Voice->SetVolume(MusicVolume / 100.0f);
    StageMusic.Voice->SetVolume(MusicVolume / 100.0f);
    for (auto& Track : Sounds) Track.Voice->SetVolume(EffectsVolume / 100.0f);
    if (EffectsVolume == 0) StopEffects();
    SyncMusic();
}

void Audio::SetMusicScene(EMusicScene Scene)
{
    MusicScene = Scene;
    StopEffects();
    SyncMusic();
}

void Audio::SetPaused(bool bPaused)
{
    bSuspended = bPaused;
    if (bPaused) StopEffects();
    SyncMusic();
}

void Audio::Play(ECue Cue)
{
    const bool bMenuSound = Cue == ECue::Hover || Cue == ECue::Click || Cue == ECue::Pickup;
    if (!bReady || EffectsVolume == 0 || (bSuspended && !bMenuSound)) return;
    auto& Track = Sounds[static_cast<std::size_t>(Cue)];
    XAUDIO2_VOICE_STATE State{};
    Track.Voice->GetState(&State, XAUDIO2_VOICE_NOSAMPLESPLAYED);
    if (State.BuffersQueued > 0) return;
    Submit(Track, false);
    Track.Voice->Start();
}

void Audio::StopEffects()
{
    if (!bReady) return;
    for (auto& Track : Sounds)
    {
        Track.Voice->Stop();
        Track.Voice->FlushSourceBuffers();
    }
}
