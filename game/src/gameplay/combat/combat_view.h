#pragma once

#include "drone/drone.h"
#include "gameplay/boss/boss_view.h"
#include "gameplay/boss/midboss_view.h"
#include "gameplay/core/core_view.h"
#include "gameplay/effects/death_view.h"
#include "gameplay/effects/boss_fire_effect.h"
#include "gameplay/effects/enemy_shot_effect.h"
#include "gameplay/effects/target_vignette.h"
#include "gameplay/effects/turret_fire_effect.h"
#include "gameplay/rendering/mesh_renderer.h"
#include "gameplay/turret/turret.h"
#include "gameplay/weapons/bullet.h"
#include "gameplay/weapons/weapon_view.h"
#include <array>
#include <filesystem>
#include <vector>

struct Camera;

namespace aegis
{
class CampaignDoor;
class CampaignEnvironment;
class StagePreview;
enum class CampaignStage;
struct PlayerView;

namespace combat
{
class AnalysisSession;
class CombatEncounter;
class CombatFeedback;
class CoreEncounter;
class DestructionEffects;
class DroneBehavior;
class TurretEncounter;
}

struct ShotPath
{
    glm::vec3 eye, target, muzzle, muzzleEnd;
    bool canSpawn{};
};

// 한 프레임을 그릴 때 필요한 상태를 CombatScene에서 읽기 전용으로 받는다.
struct CombatViewState
{
    const PlayerView& player;
    CampaignStage stage;
    bool corridorMode;
    glm::vec3 terminalPosition;
    const std::array<CampaignDoor, 4>& doors;
    const combat::CombatEncounter& battle;
    const combat::TurretEncounter& encounter;
    const combat::CoreEncounter* core;
    const combat::BossEncounter* boss;
    const combat::AnalysisSession& analysis;
    const combat::CombatFeedback& feedback;
    const combat::DestructionEffects& destruction;
    const ShotPath* shotDebug;
    // 출구 문이 열리는 동안만 있다. 다음 구역 적을 꺼진 채로 그린다.
    const StagePreview* preview{};
};

class CombatView
{
public:
    CombatView() = default;
    CombatView(const CombatView&) = delete;
    CombatView& operator=(const CombatView&) = delete;

    bool Init(const std::filesystem::path& projectDirectory);
    void Reset();
    void Update(double realDeltaTime, double gameDeltaTime, float strafeAmount, bool rotateRotor);
    // 이번 프레임 레이저들의 표적 상태로 화면 가장자리 경고 세기를 갱신한다.
    void UpdateTargetWarning(double gameDeltaTime, const std::vector<LaserTarget>& lasers);
    glm::vec3 MuzzleWorld(const PlayerView& player) const;
    void OnShot(const glm::vec3& muzzle, const glm::vec3& direction);
    void OnDroneShot(const glm::vec3& muzzle, const glm::vec3& direction);
    void OnBossFire(const glm::vec3& muzzle, const glm::vec3& direction);
    void Draw(int width, int height, const CombatViewState& state,
              const CampaignEnvironment* environment, const Camera* playerCamera,
              bool showPlayer, float weaponRaise) const;
    void Clear();

private:
    bool InitTerminal(const std::filesystem::path& root);
    void DrawEnemies(const glm::mat4& viewProjection, const CombatViewState& state) const;
    // 드론·포탑을 켜짐 밝기(encounter의 PowerOn)대로 그린다. destruction이 없으면 파편 없이 그린다.
    void DrawEncounterEnemies(const glm::mat4& viewProjection, const glm::vec3& eye,
                              const combat::TurretEncounter& encounter,
                              const combat::DestructionEffects* destruction) const;
    void DrawCoreEnemies(const glm::mat4& viewProjection, const glm::vec3& eye, const combat::CoreEncounter& core,
                         const combat::DestructionEffects* destruction) const;
    void DrawMidboss(const glm::mat4& projection, const glm::mat4& view,
                     const combat::TurretEncounter& encounter) const;
    void DrawDrone(const glm::mat4& viewProjection, const combat::DroneBehavior& droneState, float light) const;
    void DrawDroneDebris(const glm::mat4& viewProjection, const CombatViewState& state) const;
    void DrawDroneAimLines(const glm::mat4& viewProjection, const CombatViewState& state) const;
    void DrawDroneAimLine(const glm::mat4& viewProjection, const glm::vec3& eye,
                          const combat::DroneBehavior& droneState) const;
    void DrawDebugSegment(const glm::mat4& viewProjection, const glm::vec3& start,
                          const glm::vec3& end, const glm::vec3& color) const;
    void DrawShotDebug(const glm::mat4& viewProjection, const ShotPath& path) const;
    void DrawShotMarker(const glm::mat4& viewProjection, const glm::vec3& eye,
                        const glm::vec3& point, const glm::vec3& color) const;
    void DrawCollisionBoxes(const glm::mat4& viewProjection, const CombatViewState& state) const;
    void DrawBullets(const glm::mat4& projection, const glm::mat4& view, const combat::CombatEncounter& battle) const;
    void DrawTurretFire(const glm::mat4& projection, const glm::mat4& view, const CombatViewState& state) const;
    void DrawWeaponFragments(const glm::mat4& viewProjection, const combat::CombatFeedback& feedback) const;
    void DrawBox(const glm::mat4& viewProjection, const glm::vec3& minimum, const glm::vec3& maximum,
                 const glm::vec3& color) const;
    void DrawDamageFeedback(int width, int height, float strength) const;
    void DrawAnalysis(int width, int height, const combat::AnalysisSession& analysis) const;

    DeathView deathView;
    EnemyShotEffect enemyShotEffect;
    BossFireEffect bossFire;
    TargetVignetteView targetVignette;
    WeaponView weapon;
    BulletView bulletView;
    MeshRenderer terminalRenderer;
    std::vector<DrawMesh> terminalMeshes;
    Drone drone;
    BossView bossView;
    MidbossView midbossView;
    CoreView coreView;
    Turret singleModel, twinModel;
    TurretFireEffect twinFire;
    GLuint program{};
    GLuint vao{};
    GLuint vbo{};
    GLint transformLocation{-1};
    GLint colorLocation{-1};
    GLint opacityLocation{-1};
};

} // namespace aegis
