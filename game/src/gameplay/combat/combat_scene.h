// 전투 장면의 입력, 전투 갱신과 화면 표시를 연결한다.
#pragma once

#include "gameplay/campaign/campaign_door.h"
#include "gameplay/player/player_camera.h"
#include "gameplay/player/player_view.h"
#include "gameplay/turret/turret_encounter.h"
#include "gameplay/weapons/weapon_view.h"
#include "gameplay/weapons/bullet.h"
#include "drone/drone.h"
#include "gameplay/ui/analysis_session.h"
#include "gameplay/boss/boss_view.h"
#include "gameplay/boss/midboss_view.h"
#include "gameplay/core/core_encounter.h"
#include "gameplay/core/core_view.h"
#include "gameplay/turret/turret.h"
#include "gameplay/ui/korean_ui.h"
#include "combat_feedback.h"
#include "gameplay/effects/destruction_effects.h"
#include "gameplay/effects/death_view.h"
#include "combat_time.h"
#include "combat_map/combat_map_layout.generated.h"
#include <GL/glew.h>
#include <filesystem>
#include <string>

struct GLFWwindow;
struct Camera;

namespace aegis
{

class CampaignEnvironment;

class CombatScene
{
public:
    CombatScene() = default;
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
              const Camera* playerCamera = nullptr) const;
    void Clear();

    void SetCorridorMode(bool enabled);
    void SetDroneMode(bool enabled);
    void SetCombatMapMode(bool enabled);

    void SetInterlockMode();
    void SetMaintenanceMode();

    bool IsCombatMapMode() const
    {
        return combatMapMode;
    }

    void SetBossMode(bool enabled);
    void SetCoreMode();
    void PlaceStagePistols();
    bool IsCoreMode() const { return activeBattle == &core; }
    const combat::CoreEncounter& CoreState() const { return core; }

    combat::EncounterResult BattleResult() const;
    int PlayerHealth() const;
    const combat::WeaponInventory& Inventory() const;
    bool PassedCampaignExit() const;
    void CarryPlayer(int health, const combat::WeaponInventory& inventory, const PlayerView& view);

    void PopulateHud(UiPage& page) const;
    void ToggleShotDebug() { shotDebug = !shotDebug; }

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
        return corridorMode ? encounter.DoorProgress() : 0;
    }

    bool IsCorridorMode() const
    {
        return corridorMode;
    }

    std::string StatusTitle(bool paused) const;

private:
    void BeginCombatMap();
    void UpdateBattle(double realDeltaTime, double gameDeltaTime);
    void UpdateVisualEffects(double realDeltaTime, double gameDeltaTime, float strafeAmount);
    struct ShotPath
    {
        glm::vec3 eye, target, muzzle, blockedPoint;
        bool canSpawn{};
    };
    ShotPath AimShot(const glm::vec3& direction) const;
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

    glm::mat4 PlayerViewMatrix() const
    {
        return CurrentPlayerView().ViewMatrix();
    }

    void ToggleBossCover();
    void DrawEnemies(const glm::mat4& viewProjection) const;
    void DrawShotDebug(const glm::mat4& viewProjection) const;
    void DrawDebugSegment(const glm::mat4& viewProjection, const glm::vec3& start,
                          const glm::vec3& end, const glm::vec3& color) const;
    void DrawDroneAimLines(const glm::mat4& viewProjection) const;
    void DrawCollisionBoxes(const glm::mat4& viewProjection) const;
    void DrawBullets(const glm::mat4& projection, const glm::mat4& view) const;
    void DrawWeaponFragments(const glm::mat4& viewProjection) const;
    void DrawDamageFeedback(int width, int height) const;
    bool InitTerminal(const std::filesystem::path& root);
    glm::vec3 TerminalPosition() const;
    int ExitIndex() const;
    CampaignDoor* ActiveExit();
    const CampaignDoor* ActiveExit() const;
    bool ExitTarget(const glm::vec3& direction) const;
    void AddClosedDoors(std::vector<combat::Collider>& walls) const;
    std::array<CampaignDoor, 4> campaignDoors{{
        {63000, 0.f, -18.145f}, {63001, 2.6f, -31.145f}, {63002, 7.8f, -48.345f},
        {63003, 0.f, -.145f}
    }};
    combat::Collider TerminalCollider() const;
    bool TerminalTarget(const glm::vec3& direction) const;
    void DrawAnalysis(int width, int height) const;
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
    void DrawBox(const glm::mat4& viewProjection, const glm::vec3& minimum, const glm::vec3& maximum,
                 const glm::vec3& color) const;
    combat::CombatTime time;
    bool forceNormal{};
    bool shotDebug{};
    bool movementTimeAvailable{};
    double movementScale{0.05};
    combat::CombatFeedback feedback;
    combat::DestructionEffects destruction;
    DeathView deathView;
    void ObserveDestruction();
    combat::BossEncounter boss;
    BossView bossView;
    MidbossView midbossView;
    combat::CoreEncounter core;
    CoreView coreView;
    Turret singleModel, twinModel;
    bool interlockMode{};
    bool maintenanceMode{};
    bool combatMapMode{};
    bool bossCovered{};
    combat::AnalysisSession analysis;
    std::vector<DrawMesh> terminalMeshes;
    combat::TurretEncounter encounter;
    // 현재 구역에서 입력과 갱신을 받을 전투 객체를 가리킨다.
    combat::CombatEncounter* activeBattle = &encounter;
    PlayerCamera camera;
    PlayerViewInput externalView;
    WeaponView weapon;
    BulletView bulletView;
    Drone drone;
    MeshRenderer terminalRenderer;
    GLuint program{};
    GLuint vao{};
    GLuint vbo{};
    GLint transformLocation{-1};
    GLint colorLocation{-1};
    GLint opacityLocation{-1};
    bool coverHeld{};
    bool lookHeld{};
    bool analysisDragHeld{};
    bool dropHeld{};
    bool interactHeld{};
    bool corridorMode{};
    double lastX{};
    double lastY{};
    float rotY{};
    float rotX{};
};

} // namespace aegis
