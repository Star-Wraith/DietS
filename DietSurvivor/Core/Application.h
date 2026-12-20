#pragma once

#include "Input.h"
#include "../Game/FieldItems.h"
#include "../UI/Button.h"
#include "Audio.h"
#include "RankClient.h"
#include "../Game/Profile.h"
#include "Window.h"
#include "Timer.h"

#include "../Graphics/Renderer.h"
#include "../Graphics/SpriteRenderer.h"
#include "../Graphics/Texture.h"
#include "../Graphics/CombatEffects.h"
#include "../Game/PickupManager.h"
#include "../Game/Player.h"
#include "../Game/EnemyManager.h"
#include "../Game/ProjectileManager.h"
#include "../Game/UpgradeManager.h"
#include "../Game/WeaponManager.h"
#include "../Game/World.h"

/**
 * Application 클래스
 *
 * DietSurvivor의 전체 실행 흐름과
 * 게임 시스템 초기화를 관리한다.
 *
 * 주요 역할
 * - 키보드 입력 시스템 관리
 * - 윈도우 생성 및 메시지 처리
 * - DirectX 및 SpriteRenderer 초기화
 * - 게임 리소스 로딩
 * - 프레임 시간 관리
 * - 게임 로직 업데이트 및 렌더링 제어
 * - 플레이어 상태 관리 및 업데이트
 * - 적 객체 관리 및 렌더링
 * - EnemyManager를 통한 적 생성 및 관리
 * - 다수의 적 렌더링
 * - 플레이어와 적 사이의 충돌 처리
 * - 적 접촉 데미지 처리
 * - 플레이어 사망 시 게임 진행 제어
 * - WeaponManager를 통한 독립 무기 공격 관리
 * - 다중 투사체 업데이트 및 렌더링
 * - 게임 진행 상태 관리
 * - 레벨업 및 강화 선택 상태 관리
 * - 실제 게임 플레이 시간 관리
 * - UpgradeManager를 통한 강화 선택지 관리
 * - 레벨업 강화 선택 UI 렌더링
 * - 강화 아이템 정보 및 현재 강화 단계 출력
 */
class Application
{
public:
    // 프로그램 초기화 및 실행
    int Run(HINSTANCE InstanceHandle, int ShowCommand);

private:
    /**
     * EGameState 열거형
     *
     * 프레임마다 Application::GetGameState가 어떤 입력과 갱신을 처리할지 결정한다.
     * 사망과 승리를 레벨업보다 먼저 확인하므로 전투가 끝난 뒤 강화 화면이 열리지 않는다.
     * 생존 시간과 무기 쿨타임은 Playing과 BossBattle에서만 흐른다.
     */
    enum class EGameState
    {
        Title,      // 첫 화면에서 시작 입력 대기
        Playing,    // 일반 웨이브 진행
        BossBattle, // 보스가 살아 있는 동안의 전투
        Paused,     // 게임 진행을 멈추고 재개 입력 대기
        LevelUp,    // 레벨업 및 강화 선택 중
        Victory,    // 최종 보스 처치
        GameOver    // 플레이어 사망
    };

    /**
     * EMenu 열거형
     *
     * 타이틀과 일시정지 화면 위에 여는 하위 메뉴다. 닫을 때 이전 상태를 유지하고
     * 메뉴를 조작하는 동안 전투 입력과 시간이 진행되지 않게 한다.
     */
    enum class EMenu { None, Slots, Name, Records, Ranking, Codex, Shop, Settings };

    /**
     * EConfirm 열거형
     *
     * 파괴적인 동작은 기존 화면 위에서 한 번 더 확인한다.
     * 취소하면 세이브나 전투 상태를 바꾸지 않고 이전 화면으로 돌아간다.
     */
    enum class EConfirm { None, Restart, Title, Exit, Refund, DeleteSave, Changes, Display };

    /**
     * FWeaponResult 구조체
     *
     * 이번 판에 해당 무기가 실제로 감소시킨 체력과 마지막 타격으로 처치한 적 수다.
     * 기본 무기와 진화 무기는 같은 인덱스에 누적한다.
     */
    struct FWeaponResult
    {
        std::int64_t Damage = 0;
        int Kills = 0;
    };

    void UpdateField(const FCircle& Start, const FCircle& End);
    void DrawField(const FWorldView& View);
    void DrawFieldHUD(const FWorldView& View);
    void DrawCodex();
    void DrawChest();
    void PrepareChoices();
    void ShowSlots();
    void UpdateSlots();
    void DrawSlots();
    void DrawRecords();
    void DrawRanking();
    void DrawResults();
    void DrawSettingsConfirm();
    void UpdateSettingsConfirm();
    void OpenSettings();
    void CloseSettings();
    void PreviewAudio(bool bSample);
    void ApplySettings(bool bLeave);
    void SaveSettings();
    void RestoreDisplay();
    void CheckDisplayTimeout();
    void RecordHit(const FHitEvent& Hit);

    bool Clicked(const Button& Area);
    bool UpdateControls(float DeltaTime);
    void CheckFocus();
    void PauseGame(bool bPause);
    void ReturnToTitle();
    void OpenConfirm(EConfirm Action);
    void UpdateConfirm();
    void DrawConfirm();
    void UpdateSettings();
    void CancelDrag();
    void DrawPause();
    void LoadProfile(const std::filesystem::path& Path);
    void FinishRun();
    void UpdateMenu();
    void DrawShop();
    void DrawSettings();
    static ESprite GetUpgradeSprite(EUpgradeType Type, bool bEvolved);
    void DrawHUD();
    void DrawHealthBars(const FWorldView& View);
    void DrawMenu(EGameState State);

    // 아틀라스 디코딩과 그래픽 초기화를 겹쳐 실행한다.
    HRESULT InitializeGraphics(int ShowCommand);
    HRESULT RenderLoading();

    // 새 판의 전투 상태만 초기화하고 로드한 그래픽 리소스는 유지한다.
    void StartRun();

    // 게임 로직 업데이트
    void Update(float DeltaTime);

    // 일반 게임 진행 상태 업데이트
    void UpdatePlaying(float DeltaTime);

    // 레벨업 및 강화 선택 상태 업데이트
    void UpdateLevelUp();

    // 현재 획득한 강화 효과를 각 게임 시스템에 적용
    void ApplyUpgradeBonuses();

    // 게임 오브젝트 렌더링
    HRESULT Render();
    void RenderOverlay(EGameState State);

    void RenderWeapons();

    // 레벨업 강화 선택 화면 렌더링
    void RenderLevelUpUI();

    // 개별 강화 선택 카드 렌더링
    void RenderUpgradeCard(
        std::size_t ChoiceIndex,
        float X,
        float Y,
        float Width,
        float Height
    );

#ifdef _DEBUG

    static void RunStartupChecks();
    void HandleDebugInput();
    void UpdateDebugTitle();
    const wchar_t* GetGameStateText() const;

    // 오브젝트 풀 사용 통계 출력
    void PrintObjectPoolStats() const;

#endif

    // 현재 창 크기와 플레이어 위치에 맞는 월드 영역을 구한다.
    FWorldView GetView() const;
    bool IsInCombat() const;

    // 현재 게임 진행 상태 반환
    EGameState GetGameState() const;

    // 키보드 입력 상태 관리
    Input InputSystem;

    // 입력 시스템을 전달받는 윈도우
    Window MainWindow{ InputSystem };

    // DirectX 기본 렌더링 시스템
    Renderer GraphicsRenderer;

    // 2D 이미지 렌더링 시스템
    SpriteRenderer SpriteDrawer;

    // 프레임 시간 관리
    Timer FrameTimer;

    // 타이틀과 일시정지는 입력으로 전환하고 나머지 상태는 전투 결과에서 판정한다.
    bool bTitle = true;
    bool bPaused = false;

    // 프로필과 오디오 장치는 판이 바뀌어도 유지된다.
    ProfileStore Store;
    RankClient Rankings;
    int RankDifficulty = 0; // 조회 중인 탭을 바꿔도 전투 난이도는 유지한다.
    std::array<FSaveSlot, ProfileStore::SlotCount> Slots;
    std::size_t ActiveSlot = 0;
    std::size_t TargetSlot = 0;  // 생성 또는 삭제 확인 중인 슬롯만 따로 기억한다.
    bool bStorageReady = false;
    std::array<FWeaponResult, UpgradeData::WeaponCount> Results{};

    // 편집 중인 설정과 실제 적용값을 분리한다. 화면 변경의 확인 기한은 전투 시간과 독립적이다.
    FSettings AppliedSettings;
    FSettings PendingSettings;
    ULONGLONG DisplayDeadline = 0;
    bool bCloseAfterApply = false;
    bool bPreviewMusic = false;
    FProfile Profile;
    Audio Sound;
    EMenu Menu = EMenu::None;
    EConfirm Confirm = EConfirm::None;
    FPointer Mouse;
    int DragRow = -1;
    int PreviewValue = 0;
    std::size_t SelectedRow = 0;
    const wchar_t* Notice = nullptr;
    bool bSaveFailed = false;
    bool bAudioReady = false;

    /// 구르던 위치와 당시의 애니메이션 프레임을 짧게 보관하는 잔상이다.
    struct FRollTrail
    {
        FCircle Body{};
        ESprite Sprite{};
        float Life = 0;
    };
    std::array<FRollTrail, 5> Trails{};
    float TrailDelay = 0;
    float ReadyFlash = 0;
    float HitWarning = 0;
    float ComboTime = 0;
    int Combo = 0;
    int RunBestCombo = 0;
    double SurvivalTime = 0.0;

    // 캐릭터, 맵, 아이콘에 공통으로 쓰는 텍스처
    Texture AtlasTexture;

    // 플레이어 객체
    Player MainPlayer;

    // 적 생성 및 관리 시스템
    EnemyManager EnemySystem;

    // 무기별 공격 및 투사체 관리 시스템
    WeaponManager WeaponSystem;
    ProjectileManager ProjectileSystem;

    // 이번 판의 전리품과 화면 효과는 독립적으로 초기화한다.
    FieldItems Field;
    // 다중 획득 시 각 효과가 서로의 문구를 덮어쓰지 않게 독립적으로 띄운다.
    std::array<float, FieldTable.size()> PickupText{};
    int Difficulty = 0;
    int Rerolls = 0;
    int ChestRemaining = 0;
    int ChestTotal = 0;
    float Opening = 0;
    float EvolutionTime = 0;
    float CardTime = 0;
    PickupManager Loot;
    CombatEffects Effects;

    // 플레이어 강화 관리 시스템
    UpgradeManager UpgradeSystem;
    int ExperiencePercent = 0;
};
