#include "Profile.h"

#include <Windows.h>
#include <ShlObj.h>
#include <fstream>
#include <sstream>
#include <string_view>
#include <cstdint>

#pragma comment(lib, "shell32.lib")

namespace
{
    // 저장 중 잘리거나 숫자가 바뀐 파일을 감지하기 위한 FNV-1a 체크섬이다.
    std::uint32_t Checksum(const std::string& Text)
    {
        std::uint32_t Hash = 2166136261u;
        for (unsigned char Byte : Text)
        {
            Hash = (Hash ^ Byte) * 16777619u;
        }
        return Hash;
    }

    bool Decode(const std::string& Text, bool bLegacy, FProfile& Result)
    {
        std::istringstream Input(Text);
        FProfile Candidate;
        auto& Options = Candidate.Settings;
        if (!(Input >> Candidate.Gold >> Candidate.BestSeconds >> Candidate.BestKills
            >> Options.bEnemyHP)
            || Candidate.Gold < 0 || Candidate.BestSeconds < 0 || Candidate.BestKills < 0)
        {
            return false;
        }
        if (bLegacy)
        {
            // 이전 버전의 켜짐은 기존 출력 크기 그대로, 꺼짐은 무음으로 복원한다.
            bool bMusic, bSound;
            if (!(Input >> bMusic >> bSound)) return false;
            Options.Music = bMusic ? 100 : 0;
            Options.Effects = bSound ? 100 : 0;
        }
        else if (!(Input >> Options.Music >> Options.Effects >> Options.bShake
            >> Options.bDamage >> Options.bBorderless >> Options.Resolution)
            || Options.Music < 0 || Options.Music > 100 || Options.Effects < 0 || Options.Effects > 100
            || Options.Resolution < 0 || Options.Resolution >= static_cast<int>(FSettings::Widths.size()))
        {
            return false;
        }
        for (std::size_t Index = 0; Index < TrainingTable.size(); ++Index)
        {
            auto& Level = Candidate.Levels[Index];
            if (!(Input >> Level) || Level < 0 || Level > TrainingTable[Index].MaxLevel)
            {
                return false;
            }
        }
        Input >> std::ws;
        if (!Input.eof()) return false;
        Result = Candidate;
        return true;
    }
}

int FProfile::Value(ETraining Type) const
{
    const auto Index = static_cast<std::size_t>(Type);
    return Levels[Index] * TrainingTable[Index].Amount;
}

int FProfile::Price(std::size_t Index) const
{
    return TrainingTable[Index].BasePrice * (Levels[Index] + 1);
}

bool FProfile::Purchase(std::size_t Index)
{
    if (Index >= TrainingTable.size() || Levels[Index] >= TrainingTable[Index].MaxLevel
        || Gold < Price(Index))
    {
        return false;
    }
    Gold -= Price(Index);
    ++Levels[Index];
    return true;
}

FUpgradeBonuses FProfile::GetBonuses() const
{
    FUpgradeBonuses Bonuses;
    Bonuses.MaxHPBonus = Value(ETraining::Health);
    Bonuses.AttackDamageBonus = Value(ETraining::Damage);
    Bonuses.CooldownPercent = Value(ETraining::Haste);
    Bonuses.MoveSpeedBonus = static_cast<float>(Value(ETraining::Speed));
    Bonuses.ExperiencePercent = Value(ETraining::Experience);
    return Bonuses;
}

std::filesystem::path ProfileStore::DefaultPath()
{
    PWSTR Folder = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &Folder))) return {};
    const std::filesystem::path Root(Folder);
    CoTaskMemFree(Folder);
    return Root / L"DietSurvivor" / L"profile.sav";
}

ProfileStore::ELoadResult ProfileStore::Load(const std::filesystem::path& File, FProfile& Profile)
{
    Path.clear();
    Profile = {};
    std::error_code Error;
    if (File.empty()) return ELoadResult::Unavailable;
    if (!std::filesystem::exists(File, Error))
    {
        if (Error) return ELoadResult::Unavailable;
        Path = File;
        return ELoadResult::New;
    }

    std::ifstream Input(File, std::ios::binary);
    const auto Size = std::filesystem::file_size(File, Error);
    if (!Input || Error) return ELoadResult::Unavailable;
    if (Size <= 1024)
    {
        std::string Header, Body;
        std::uint32_t Hash = 0;
        std::getline(Input, Header);
        if (Header.ends_with('\r')) Header.pop_back();
        // 다른 버전으로 저장한 정상 파일을 덮어쓰지 않는다.
        constexpr std::string_view Prefix = "DietSurvivor ";
        const bool bLegacy = Header == "DietSurvivor 1";
        const bool bKnown = bLegacy || Header == "DietSurvivor 2";
        if (Header.starts_with(Prefix) && !bKnown
            && Header.size() > Prefix.size()
            && Header.find_first_not_of("0123456789", Prefix.size()) == std::string::npos)
            return ELoadResult::Unavailable;
        if (bKnown && std::getline(Input, Body) && Input >> Hash
            && Input.peek() == EOF && Hash == Checksum(Body) && Decode(Body, bLegacy, Profile))
        {
            Path = File;
            return ELoadResult::Loaded;
        }
        if (Input.bad()) return ELoadResult::Unavailable;
    }

    // 손상 원본을 덮어쓰지 않고 보관한 경우에만 새 저장을 허용한다.
    Input.close();
    const auto Backup = File.wstring() + L"." + std::to_wstring(GetTickCount64()) + L".bad";
    if (!MoveFileW(File.c_str(), Backup.c_str())) return ELoadResult::Unavailable;
    Path = File;
    return ELoadResult::Recovered;
}

bool ProfileStore::Save(const FProfile& Profile) const
{
    if (Path.empty()) return false;
    std::error_code Error;
    std::filesystem::create_directories(Path.parent_path(), Error);
    if (Error) return false;

    const auto& Options = Profile.Settings;
    std::ostringstream Values;
    Values << Profile.Gold << ' ' << Profile.BestSeconds << ' ' << Profile.BestKills
        << ' ' << Options.bEnemyHP << ' ' << Options.Music << ' ' << Options.Effects
        << ' ' << Options.bShake << ' ' << Options.bDamage << ' ' << Options.bBorderless
        << ' ' << Options.Resolution;
    for (int Level : Profile.Levels) Values << ' ' << Level;
    const auto Body = Values.str();

    // 완성된 임시 파일만 기존 파일과 교체해 기록 도중 종료되어도 이전 파일을 유지한다.
    const auto Temp = Path.wstring() + L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
    std::ofstream Output(Temp, std::ios::binary | std::ios::trunc);
    if (!Output) return false;
    Output << "DietSurvivor 2\n" << Body << '\n' << Checksum(Body);
    Output.close();
    if (Output && MoveFileExW(Temp.c_str(), Path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return true;
    DeleteFileW(Temp.c_str());
    return false;
}

bool ProfileStore::DeleteSave() const
{
    // Load에서 검증한 현재 저장 파일만 삭제한다. 손상 백업과 다른 파일은 보존한다.
    if (Path.empty()) return false;
    if (DeleteFileW(Path.c_str())) return true;
    const DWORD Error = GetLastError();
    return Error == ERROR_FILE_NOT_FOUND || Error == ERROR_PATH_NOT_FOUND;
}
