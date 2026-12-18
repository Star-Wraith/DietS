#include "Profile.h"

#include <Windows.h>
#include <ShlObj.h>
#include <fstream>
#include <sstream>
#include <string_view>

#pragma comment(lib, "shell32.lib")

namespace
{
    using Path = std::filesystem::path;
    constexpr auto SlotHeader = "DietSurvivorSlot 3";
    constexpr auto SettingsHeader = "DietSurvivorSettings 3";

    // 우발적인 파일 손상을 감지하는 FNV-1a 체크섬이다.
    std::uint32_t Checksum(const std::string& Text)
    {
        std::uint32_t Hash = 2166136261u;
        for (unsigned char Byte : Text) Hash = (Hash ^ Byte) * 16777619u;
        return Hash;
    }

    Path Backup(Path File)
    {
        return File.replace_extension(L".bak");
    }

    bool Absent(const Path& File)
    {
        std::error_code Error;
        return !std::filesystem::exists(File, Error) && !Error;
    }

    // 임시 파일을 완전히 닫은 뒤에만 대상을 교체한다.
    bool Write(const Path& File, const std::string& Header, const std::string& Body)
    {
        const auto Temp = File.wstring() + L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
        std::ofstream Output(Temp, std::ios::binary | std::ios::trunc);
        if (!Output) return false;
        Output << Header << '\n' << Body << '\n' << Checksum(Body);
        Output.close();
        if (Output && MoveFileExW(Temp.c_str(), File.c_str(),
            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
        DeleteFileW(Temp.c_str());
        return false;
    }

    ESlotState Read(const Path& File, std::string_view Expected, std::string& Body, int& Version)
    {
        if (Absent(File)) return ESlotState::Empty;
        std::error_code Error;
        const auto Size = std::filesystem::file_size(File, Error);
        std::ifstream Input(File, std::ios::binary);
        if (Error || !Input) return ESlotState::Unavailable;
        if (Size > 4096) return ESlotState::Damaged;
        std::string Header;
        std::getline(Input, Header);
        if (Header.ends_with('\r')) Header.pop_back();
        // 같은 종류의 파일만 이전하며 알 수 없는 상위 버전은 보존한다.
        const auto Prefix = Expected.substr(0, Expected.size() - 1);
        Version = Header.empty() ? 0 : Header.back() - '0';
        if (Header.size() != Expected.size() || !Header.starts_with(Prefix)
            || Version < 1 || Version > Expected.back() - '0')
        {
            // 인식할 수 있는 다른 버전은 손상으로 취급하거나 자동 교체하지 않는다.
            return Header.starts_with("DietSurvivor") ? ESlotState::Unavailable : ESlotState::Damaged;
        }
        std::uint32_t Hash = 0;
        if (!std::getline(Input, Body) || !(Input >> Hash) || Input.peek() != EOF || Hash != Checksum(Body))
            return Input.bad() ? ESlotState::Unavailable : ESlotState::Damaged;
        return ESlotState::Ready;
    }

    bool DecodeOptions(std::istream& Input, FSettings& Options, bool bVersionOne)
    {
        if (!(Input >> Options.bEnemyHP)) return false;
        if (bVersionOne)
        {
            bool bMusic, bSound;
            if (!(Input >> bMusic >> bSound)) return false;
            Options.Music = bMusic ? 100 : 0;
            Options.Effects = bSound ? 100 : 0;
            return true;
        }
        return (Input >> Options.Music >> Options.Effects >> Options.bShake
            >> Options.bDamage >> Options.bBorderless >> Options.Resolution)
            && Options.Music >= 0 && Options.Music <= 100 && Options.Effects >= 0 && Options.Effects <= 100
            && Options.Resolution >= 0 && Options.Resolution < static_cast<int>(FSettings::Widths.size());
    }

    bool DecodeProfile(std::istream& Input, FProfile& P, FSettings* Legacy = nullptr, int Version = 3)
    {
        if (!(Input >> P.Gold >> P.BestSeconds >> P.BestKills)
            || P.Gold < 0 || P.BestSeconds < 0 || P.BestKills < 0) return false;
        if (Legacy && !DecodeOptions(Input, *Legacy, Version == 1)) return false;
        for (std::size_t I = 0; I < static_cast<std::size_t>(ETraining::Reroll); ++I)
        {
            auto& Level = P.Levels[I];
            if (!(Input >> Level) || Level < 0 || Level > TrainingTable[I].MaxLevel) return false;
        }
        // v1/v2는 구매액을 저장하지 않아 당시의 단계별 가격을 합산한다.
        const auto TrainingCost = [&](bool bPrevious)
        {
            constexpr int Old[] = { 15, 25, 25, 15, 20, 20, 120, 80 };
            static_assert(std::size(Old) == TrainingTable.size());
            int Cost = 0;
            for (std::size_t I = 0; I < P.Levels.size(); ++I)
            {
                const int N = P.Levels[I];
                Cost += (bPrevious ? Old[I] : TrainingTable[I].BasePrice) * N * (N + 1) / 2;
            }
            return Cost;
        };
        if (Legacy)
        {
            // 구버전에 없던 누적 통계는 이전 시점 이후부터 집계한다.
            P.Name = L"러너1";
            P.TrainingSpent = TrainingCost(true);
            return (Input >> std::ws).eof();
        }

        int Length = 0;
        if (!(Input >> P.LastPlayed >> P.TotalSeconds >> P.Runs >> P.Wins >> P.Losses
            >> P.TotalKills >> P.TotalGold >> P.FastestWin >> Length)
            || Length < 1 || Length > 10 || P.FastestWin < 0) return false;
        for (auto Value : { P.LastPlayed, P.TotalSeconds, P.Runs, P.Wins, P.Losses, P.TotalKills, P.TotalGold })
            if (Value < 0 || Value > 1000000000000000LL) return false;
        if (P.Runs != P.Wins + P.Losses || P.LastPlayed > 32503680000LL) return false;

        // 윈도우 문자 코드를 숫자로 기록해 시스템 코드 페이지와 무관하게 한글을 복원한다.
        for (int I = 0; I < Length; ++I)
        {
            int Code;
            if (!(Input >> Code) || Code < 33 || Code > 0xFFFF || (Code >= 0xD800 && Code <= 0xDFFF))
                return false;
            P.Name.push_back(static_cast<wchar_t>(Code));
        }
        if (Version >= 2)
        {
            int& Reroll = P.Levels[static_cast<std::size_t>(ETraining::Reroll)];
            if (!(Input >> Reroll >> P.DifficultyUnlocked >> P.Discovered)
                || Reroll < 0 || Reroll > TrainingTable.back().MaxLevel
                || P.DifficultyUnlocked < 0 || P.DifficultyUnlocked > 2
                || P.Discovered >= (1u << UpgradeData::WeaponCount)) return false;
        }
        else if (P.Wins > 0) P.DifficultyUnlocked = 1;
        if (Version < 3) P.TrainingSpent = TrainingCost(true);
        else if (!(Input >> P.TrainingSpent >> P.BestCombo) || P.BestCombo < 0
            || P.TrainingSpent < TrainingCost(true) || P.TrainingSpent > TrainingCost(false)) return false;
        return (Input >> std::ws).eof();
    }

    // 구버전 본문을 읽은 뒤 백업할 때도 헤더와 본문이 같은 버전이 되도록 변환한다.
    std::string Encode(const FProfile& P)
    {
        std::ostringstream Values;
        Values << P.Gold << ' ' << P.BestSeconds << ' ' << P.BestKills;
        for (std::size_t I = 0; I < static_cast<std::size_t>(ETraining::Reroll); ++I)
            Values << ' ' << P.Levels[I];
        Values << ' ' << P.LastPlayed << ' ' << P.TotalSeconds << ' ' << P.Runs << ' ' << P.Wins
            << ' ' << P.Losses << ' ' << P.TotalKills << ' ' << P.TotalGold << ' ' << P.FastestWin
            << ' ' << P.Name.size();
        for (wchar_t Ch : P.Name) Values << ' ' << static_cast<int>(Ch);
        Values << ' ' << P.RerollsUnlocked() << ' ' << P.DifficultyUnlocked << ' ' << P.Discovered
            << ' ' << P.TrainingSpent << ' ' << P.BestCombo;
        return Values.str();
    }

    ESlotState ReadProfile(const Path& File, FProfile& Profile, std::string& Body)
    {
        int Version = 0;
        const auto Status = Read(File, SlotHeader, Body, Version);
        if (Status != ESlotState::Ready) return Status;
        std::istringstream Input(Body);
        FProfile Candidate;
        if (!DecodeProfile(Input, Candidate, nullptr, Version)) return ESlotState::Damaged;
        if (Version < 3) Body = Encode(Candidate);
        Profile = Candidate;
        return ESlotState::Ready;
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
    TrainingSpent += Price(Index);
    Gold -= Price(Index);
    ++Levels[Index];
    return true;
}

bool FProfile::RefundTraining()
{
    if (TrainingSpent <= 0 || Gold > INT_MAX - TrainingSpent) return false;
    Gold += TrainingSpent;
    Levels.fill(0);
    TrainingSpent = 0;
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

std::filesystem::path ProfileStore::SlotFile(std::size_t Index) const
{
    return Root / (L"SaveSlot" + std::to_wstring(Index + 1) + L".sav");
}

bool ProfileStore::Initialize(const Path& LegacyFile, FSettings& Settings)
{
    Root.clear();
    bDamagedFile = false;
    Settings = {};
    if (LegacyFile.empty() || !LegacyFile.has_parent_path()) return false;
    std::error_code Error;
    std::filesystem::create_directories(LegacyFile.parent_path(), Error);
    if (Error) return false;
    Root = LegacyFile.parent_path();

    // 손상 파일은 따로 보관한다. 잠긴 파일이나 다른 버전은 변경하지 않는다.
    const auto Preserve = [this](const Path& File)
    {
        const auto Copy = File.wstring() + L"." + std::to_wstring(GetTickCount64()) + L".damaged";
        if (!MoveFileW(File.c_str(), Copy.c_str())) return false;
        bDamagedFile = true;
        return true;
    };
    const auto OptionsFile = Root / L"Settings.sav";
    std::string Body;
    int OptionsVersion = 0;
    auto Status = Read(OptionsFile, SettingsHeader, Body, OptionsVersion);
    if (Status == ESlotState::Ready)
    {
        FSettings Loaded;
        std::istringstream Input(Body);
        if (DecodeOptions(Input, Loaded, false) &&
            (OptionsVersion == 1 || ((Input >> Loaded.WeaponOpacity) && Loaded.WeaponOpacity >= 0 && Loaded.WeaponOpacity <= 100))
            && (OptionsVersion < 3 || (Input >> Loaded.bDamageWarning))
            && (Input >> std::ws).eof()) Settings = Loaded;
        else Status = ESlotState::Damaged;
    }
    if (Status == ESlotState::Unavailable) return false;
    if (Status == ESlotState::Damaged)
    {
        if (!Preserve(OptionsFile)) return false;
        Status = ESlotState::Empty;
    }

    int LegacyVersion = 0;
    const auto LegacyStatus = Read(LegacyFile, "DietSurvivor 2", Body, LegacyVersion);
    if (LegacyStatus == ESlotState::Empty) return true;
    if (LegacyStatus == ESlotState::Damaged) return Preserve(LegacyFile);
    if (LegacyStatus != ESlotState::Ready) return false;
    FProfile Old;
    FSettings Options;
    std::istringstream Input(Body);
    if (!DecodeProfile(Input, Old, &Options, LegacyVersion)) return Preserve(LegacyFile);

    // 이전 도중 종료됐을 때는 아직 없는 파일만 생성하며 기존 슬롯은 덮어쓰지 않는다.
    if (Status == ESlotState::Empty)
    {
        if (!SaveSettings(Options)) return false;
        Settings = Options;
    }
    if (Absent(SlotFile(0)) && Absent(Backup(SlotFile(0))) && !Save(0, Old)) return false;
    if (!ReadSlot(0).CanPlay() || Read(OptionsFile, SettingsHeader, Body, OptionsVersion) != ESlotState::Ready) return false;
    // 원본의 이름을 바꿔 다음 시작 때 같은 기록을 다시 가져오지 않는다.
    return MoveFileW(LegacyFile.c_str(), (Root / L"SaveSlot1.legacy").c_str()) != FALSE;
}

FSaveSlot ProfileStore::ReadSlot(std::size_t Index) const
{
    FSaveSlot Slot;
    if (Root.empty() || Index >= SlotCount) return { ESlotState::Unavailable, {} };
    const auto File = SlotFile(Index);
    std::string Body;
    Slot.State = ReadProfile(File, Slot.Data, Body);
    if (Slot.State == ESlotState::Ready || Slot.State == ESlotState::Unavailable) return Slot;
    // 정상 백업을 먼저 검증하고 복원한다. 손상된 본문으로 백업을 덮어쓰지 않는다.
    const auto Status = ReadProfile(Backup(File), Slot.Data, Body);
    if (Status == ESlotState::Ready)
        Slot.State = Write(File, SlotHeader, Body) ? ESlotState::Restored : ESlotState::Unavailable;
    else if (Status != ESlotState::Empty) Slot.State = Status;
    return Slot;
}

bool ProfileStore::Save(std::size_t Index, const FProfile& P) const
{
    if (Root.empty() || Index >= SlotCount) return false;
    const auto File = SlotFile(Index);
    const auto Body = Encode(P);
    std::istringstream Verify(Body);
    FProfile Previous;
    if (!DecodeProfile(Verify, Previous)) return false;
    std::string Old;
    const auto Status = ReadProfile(File, Previous, Old);
    if (Status == ESlotState::Empty)
    {
        // 최초 저장이 실패하면 새 슬롯을 만들지 않는다. 백업 실패 시에도 정상 본문을 보존한다.
        if (!Absent(Backup(File)) || !Write(File, SlotHeader, Body)) return false;
        Write(Backup(File), SlotHeader, Body);
        return true;
    }
    if (Status != ESlotState::Ready || !Write(Backup(File), SlotHeader, Old)) return false;
    return Write(File, SlotHeader, Body);
}

bool ProfileStore::SaveSettings(const FSettings& Options) const
{
    if (Root.empty()) return false;
    std::ostringstream Values;
    Values << Options.bEnemyHP << ' ' << Options.Music << ' ' << Options.Effects
        << ' ' << Options.bShake << ' ' << Options.bDamage << ' ' << Options.bBorderless
        << ' ' << Options.Resolution << ' ' << Options.WeaponOpacity << ' ' << Options.bDamageWarning;
    return Write(Root / L"Settings.sav", SettingsHeader, Values.str());
}

bool ProfileStore::DeleteSlot(std::size_t Index) const
{
    if (Root.empty() || Index >= SlotCount) return false;
    const auto File = SlotFile(Index);
    // 본문이 잠겨 있을 때 백업만 잃지 않도록 세 파일의 삭제 권한을 먼저 확인한다.
    const auto Archive = Root / L"SaveSlot1.legacy";
    const auto CanRemove = [](const Path& Target)
    {
        if (Absent(Target)) return true;
        if (GetFileAttributesW(Target.c_str()) & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_DIRECTORY)) return false;
        const HANDLE Handle = CreateFileW(Target.c_str(), DELETE,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (Handle == INVALID_HANDLE_VALUE) return false;
        CloseHandle(Handle);
        return true;
    };
    if (!CanRemove(File) || !CanRemove(Backup(File)) || (Index == 0 && !CanRemove(Archive))) return false;
    const auto Remove = [](const Path& Target)
    {
        return Absent(Target) || DeleteFileW(Target.c_str()) != FALSE;
    };
    // 본문부터 지우면 다음 실행 때 백업에서 슬롯이 다시 만들어질 수 있다.
    if (Index == 0 && !Remove(Archive)) return false;
    return Remove(Backup(File)) && Remove(File);
}
