// 전투 장면의 입력, 전투 갱신과 화면 표시를 연결한다.
#pragma once

#include "audio/sound_table.h"
#include "gameplay/campaign/campaign_door.h"
#include "gameplay/campaign/campaign_flow.h"
#include "gameplay/player/player_camera.h"
#include "gameplay/player/player_view.h"
#include "gameplay/turret/turret_encounter.h"
#include "gameplay/ui/analysis_session.h"
#include "gameplay/boss/boss_encounter.h"
#include "gameplay/core/core_encounter.h"
#include "gameplay/ui/korean_ui.h"
#include "combat_feedback.h"
#include "gameplay/effects/destruction_effects.h"
#include "combat_time.h"
#include "combat_view.h"
#include "stage_preview.h"
#include <filesystem>
#include <string>
#include <utility>

struct GLFWwindow;
struct Camera;

namespace aegis
{

class CampaignEnvironment;

class CombatScene
{
public:
    CombatScene();
    CombatScene(const CombatScene&) = delete;
    CombatScene& operator=(const CombatScene&) = delete;

    bool Init(const std::filesystem::path& projectDirectory);
    void Reset();
    bool SetPlayerView(const PlayerView& view);

    void ClearPlayerView()
    {
        if (analysis.Active())
        {
            return;
        }
        externalView.Clear();
        lookHeld = false;
    }

    bool HasExternalPlayerView() const
    {
        return externalView.Active();
    }

    PlayerView CurrentPlayerView() const;
    void SampleInput(GLFWwindow* window, bool canReceiveInput, bool fireClicked);
    void Update(double realDeltaTime, double gameDeltaTime, float strafeAmount = 0.f);
    void Draw(int width, int height,
              const CampaignEnvironment* environment = nullptr,
              const Camera* playerCamera = nullptr, bool showPlayer = true, float weaponRaise = 1.f) const;
    CampaignDoor& EntryDoor() { return campaignDoors.back(); }
    const CampaignDoor& EntryDoor() const { return campaignDoors.back(); }
    void Clear();

    void LoadStage(CampaignStage nextStage);
    void SetDroneMode(bool enabled);
    void SetBossMode(bool enabled);
    void PlaceStagePistols();
    // 바로가기로 들어갈 때 문 상태를 정상 진행과 같게 맞춘다. 앞 스테이지 출구는 열림, 나머지는 잠김.
    void PrepareDoorsFor(CampaignStage target);
    bool IsCoreMode() const { return activeBattle == &core; }
    const combat::CoreEncounter& CoreState() const { return core; }

    combat::EncounterResult BattleResult() const;
    int PlayerHealth() const;
    const combat::WeaponInventory& Inventory() const;
    bool PassedCampaignExit() const;
    void CarryPlayer(int health, const combat::WeaponInventory& inventory, const PlayerView& view);
    // 문을 넘어 들어온 구역의 적을 가까운 순서로 켠다(진행으로 들어왔을 때만).
    void StartPowerOn() { activeBattle->StartPowerOn(PlayerEye()); }

    void PopulateHud(UiPage& page) const;
    void ToggleShotDebug() { shotDebug = !shotDebug; }
    // F9 치트(무적·무한 탄약). 스테이지를 바꿔도 유지되도록 모든 전투에 같은 값을 넣는다.
    void ToggleCheat()
    {
        cheat = !cheat;
        encounter.SetCheat(cheat);
        core.SetCheat(cheat);
        boss.SetCheat(cheat);
    }

    bool DeathStarted() const
    {
        return destruction.DeathStarted();
    }

    bool DeathPlaying() const
    {
        return destruction.DeathPlaying();
    }

    const combat::DestructionEffects& Destruction() const
    {
        return destruction;
    }

    const combat::CombatFeedback& Feedback() const
    {
        return feedback;
    }

    double PreviewTimeScale() const
    {
        return movementTimeAvailable ? movementScale : 1.0;
    }

    void SetMovementTimeScale(double scale)
    {
        if (std::isfinite(scale) && scale >= 0.05 && scale <= 1)
        {
            movementScale = scale;
            movementTimeAvailable = true;
        }
    }

    std::vector<combat::Collider> PlayerObstacles() const;
    std::wstring TimeStatus() const;
    std::string TimeDebug() const;

    const combat::CombatTime& TimeState() const
    {
        return time;
    }

    int BossCoreHits() const
    {
        return IsCoreMode() ? core.CoreHits() : boss.CoreHits();
    }

    bool IsBossMode() const
    {
        return activeBattle == &boss;
    }

    bool IsDroneMode() const
    {
        return activeBattle == &encounter && encounter.IsDroneMode();
    }

    bool AnalysisActive() const
    {
        return analysis.Active();
    }

    void OpenEntryAnalysis() { analysis.Open(); }
    void ScrollAnalysis(double wheelSteps) { analysis.Zoom(wheelSteps); }

    bool CloseAnalysis()
    {
        return analysis.Close();
    }

    const combat::AnalysisSession& AnalysisState() const
    {
        return analysis;
    }

    bool CanAnalyze() const
    {
        return activeBattle == &encounter && encounter.CanAnalyze();
    }

    float DoorProgress() const
    {
        return IsCorridorMode() ? encounter.DoorProgress() : 0;
    }

    bool IsCorridorMode() const
    {
        return activeBattle == &encounter && encounter.HasEnvironment();
    }

    std::string StatusTitle(bool paused) const;

    // 이번 프레임에 모은 효과음 요청을 가져가고 비운다(GameScene이 재생한다).
    std::vector<audio::SoundEvent> TakeSounds() { return std::exchange(sounds, {}); }
    // 지금 울려야 하는 반복음(깨어 있는 드론 비행음, 발사 중인 중간 보스 빔).
    std::vector<audio::LoopSource> LoopSources() const;

private:
    void PushSound(audio::SoundId id);
    void PushSound(audio::SoundId id, const glm::vec3& position);
    // 구역을 불러오거나 다시 시작한 직후의 상태를 기억해 그 순간에는 소리를 내지 않는다.
    void RememberSoundStates();
    // 전투 기록과 상태 변화(중간 보스·코어 단계, 문, 파괴)를 소리 요청으로 바꾼다.
    void CollectSounds();

    void BeginCombatMap();
    void PrepareEntry();
    void PrepareCorridor();
    void PrepareInterlock();
    void PrepareMaintenance();
    void PrepareCore();
    void UpdateBattle(double realDeltaTime, double gameDeltaTime);
    void UpdateVisualEffects(double realDeltaTime, double gameDeltaTime, float strafeAmount);
    ShotPath AimShot(const glm::vec3& direction) const;
    ShotPath BuildShotDebug(const glm::vec3& direction) const;
    bool CanFire() const;
    bool Fire(const glm::vec3& direction);
    glm::vec3 CameraRoot() const;

    glm::vec3 PlayerEye() const
    {
        return CurrentPlayerView().eye;
    }

    glm::vec3 PlayerForward() const
    {
        return CurrentPlayerView().forward;
    }

    void ToggleBossCover();
    glm::vec3 TerminalPosition() const;
    int ExitIndex() const;
    CampaignDoor* ActiveExit();
    const CampaignDoor* ActiveExit() const;
    bool ExitTarget(const glm::vec3& direction) const;
    void AddClosedDoors(std::vector<combat::Collider>& walls) const;
    std::array<CampaignDoor, 4> campaignDoors;
    combat::Collider TerminalCollider() const;
    bool TerminalTarget(const glm::vec3& direction) const;
    enum class Interaction
    {
        None,
        DoorLocked,
        OpenDoor,
        TerminalLocked,
        Analyze,
        PickUpWeapon
    };
    Interaction FindInteraction(const glm::vec3& direction) const;
    bool Interact(const glm::vec3& direction);
    combat::CombatTime time;
    bool forceNormal{};
    bool shotDebug{};
    bool cheat{};
    bool movementTimeAvailable{};
    double movementScale{0.05};
    combat::CombatFeedback feedback;
    combat::DestructionEffects destruction;
    std::vector<audio::SoundEvent> sounds;
    combat::LaserPhase midbossPhase{};
    bool midbossAlive{};
    combat::MagneticPhase corePhase{};
    std::array<DoorState, 4> doorStates{};
    int lastBursts{};
    void ObserveDestruction();
    // 지금 화면에 있는 레이저마다 플레이어를 겨누는지 모은다(붉은 가장자리 경고용).
    std::vector<LaserTarget> CollectLaserTargets(float gameDeltaTime) const;
    combat::BossEncounter boss;
    combat::CoreEncounter core;
    CampaignStage stage{CampaignStage::Entry};
    bool bossCovered{};
    combat::AnalysisSession analysis;
    combat::TurretEncounter encounter;
    // 출구 문이 열리는 동안 문 너머에 꺼진 채로 보여줄 다음 구역의 적.
    StagePreview preview;
    // 현재 구역에서 입력과 갱신을 받을 전투 객체를 가리킨다.
    combat::CombatEncounter* activeBattle = &encounter;
    PlayerCamera camera;
    PlayerViewInput externalView;
    CombatView combatView;
    bool coverHeld{};
    bool lookHeld{};
    bool analysisDragHeld{};
    bool dropHeld{};
    bool interactHeld{};
    double lastX{};
    double lastY{};
    float rotY{};
    float rotX{};
};

} // namespace aegis
