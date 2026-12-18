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

    // 120 BPM, 8마디. 멜로디 아래에 베이스와 엇박 화음을 같은 버퍼에 섞어 반복한다.
    void Compose(std::vector<short>& Music)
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
    if (Music.Voice) Music.Voice->DestroyVoice();
    if (Master) Master->DestroyVoice();
}

bool Audio::Initialize()
{
    if (FAILED(XAudio2Create(Engine.GetAddressOf())) || FAILED(Engine->CreateMasteringVoice(&Master)))
        return false;

    const WAVEFORMATEX Format{ WAVE_FORMAT_PCM, 1, Rate, Rate * 2, 2, 16, 0 };
    if (FAILED(Engine->CreateSourceVoice(&Music.Voice, &Format))) return false;
    Compose(Music.Samples);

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
    Build(ECue::Hover, Rate / 25, { 69 });
    Build(ECue::Click, Rate / 24, { 74, 81 });
    for (auto& Track : Sounds)
        if (FAILED(Engine->CreateSourceVoice(&Track.Voice, &Format))) return false;

    Submit(Music, true);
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
    // 음악 버퍼는 초기화 시 한 번만 제출한다. 재개할 때 멈춘 위치부터 이어서 재생한다.
    if (MusicVolume > 0 && !bSuspended && !bResultScreen) Music.Voice->Start();
    else Music.Voice->Stop();
}

void Audio::SetOptions(int MusicPercent, int EffectsPercent)
{
    MusicVolume = std::clamp(MusicPercent, 0, 100);
    EffectsVolume = std::clamp(EffectsPercent, 0, 100);
    if (!bReady) return;
    Music.Voice->SetVolume(MusicVolume / 100.0f);
    for (auto& Track : Sounds) Track.Voice->SetVolume(EffectsVolume / 100.0f);
    if (EffectsVolume == 0) StopEffects();
    SyncMusic();
}

void Audio::SetResultScreen(bool bVisible)
{
    // 결과음과 겹치지 않게 전투음과 배경 음악을 끈다. 창을 복원해도 결과 화면에서는 음악을 재개하지 않는다.
    bResultScreen = bVisible;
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
