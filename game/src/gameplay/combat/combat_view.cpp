// 전투 화면의 그리기 순서와 OpenGL 자원을 관리한다.
#include "combat_view.h"
#include "camera/Camera.h"
#include "combat_feedback.h"
#include "combat_map/terminal_layout.generated.h"
#include "gameplay/campaign/campaign_environment.h"
#include "gameplay/core/core_encounter.h"
#include "gameplay/effects/destruction_effects.h"
#include "gameplay/player/player_view.h"
#include "gameplay/turret/turret_encounter.h"
#include "gameplay/ui/analysis_session.h"
#include "loader/Shader.h"
#include "stage_preview.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>

namespace aegis
{
bool CombatView::Init(const std::filesystem::path& projectDirectory)
{
    Clear();
    const auto shaderDirectory = projectDirectory / "shaders";
    program = LoadShaderProgram(shaderDirectory / "combat_box.vert", shaderDirectory / "combat_box.frag");
    if (!program)
    {
        return false;
    }
    transformLocation = glGetUniformLocation(program, "transform");
    colorLocation = glGetUniformLocation(program, "color");
    opacityLocation = glGetUniformLocation(program, "opacity");
    const glm::vec3 corners[] = {{-0.5f, -0.5f, -0.5f}, {0.5f, -0.5f, -0.5f}, {0.5f, 0.5f, -0.5f},
                                 {-0.5f, 0.5f, -0.5f},  {-0.5f, -0.5f, 0.5f}, {0.5f, -0.5f, 0.5f},
                                 {0.5f, 0.5f, 0.5f},    {-0.5f, 0.5f, 0.5f}};
    const unsigned indices[] = {0, 2, 1, 0, 3, 2, 4, 5, 6, 4, 6, 7, 0, 4, 7, 0, 7, 3,
                                1, 2, 6, 1, 6, 5, 0, 1, 5, 0, 5, 4, 3, 7, 6, 3, 6, 2};
    std::vector<glm::vec3> vertices;
    for (unsigned index : indices)
    {
        vertices.push_back(corners[index]);
    }
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec3), vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    if (!deathView.Init(projectDirectory) || !enemyShotEffect.Init(projectDirectory) ||
        !weapon.Init(projectDirectory) || !bulletView.Init(projectDirectory) || !terminalRenderer.Init(shaderDirectory) ||
        !drone.Init(projectDirectory) || !InitTerminal(projectDirectory) || !bossView.Init(projectDirectory) ||
        !midbossView.Init(projectDirectory) ||
        !coreView.Init(projectDirectory) || !singleModel.Init(projectDirectory, combat::TurretType::SingleC, &TwinFire) ||
        !twinModel.Init(projectDirectory, combat::TurretType::Twin, &TwinFire) ||
        !twinFire.Init(projectDirectory, TwinFire) || !bossFire.Init(projectDirectory, BossEmGround) ||
        !targetVignette.Init(projectDirectory))
    {
        Clear();
        return false;
    }
    return true;
}

bool CombatView::InitTerminal(const std::filesystem::path& root)
{
    ModelData model;
    std::string error;
    if (!LoadModel(root / terminal_asset::mesh, model, error))
    {
        std::cerr << error << '\n';
        return false;
    }
    std::size_t triangles = 0;
    for (const auto& mesh : model.meshes)
    {
        triangles += mesh.indices.size() / 3;
        auto& gpu = terminalMeshes.emplace_back();
        if (!gpu.Upload(mesh, model.materials.at(mesh.materialIndex)))
        {
            return false;
        }
    }
    return triangles == terminal_asset::triangles;
}

void CombatView::Reset()
{
    weapon.Reset();
    drone.Reset();
    enemyShotEffect.Reset();
    bossFire.Reset();
    targetVignette.Reset();
}

void CombatView::UpdateTargetWarning(double gameDeltaTime, const std::vector<LaserTarget>& lasers)
{
    targetVignette.Update(static_cast<float>(gameDeltaTime), lasers);
}

void CombatView::Update(double realDeltaTime, double gameDeltaTime, float strafeAmount, bool rotateRotor)
{
    if (rotateRotor)
    {
        drone.UpdateRotor(gameDeltaTime);
    }
    weapon.Update(realDeltaTime, gameDeltaTime, strafeAmount);
    enemyShotEffect.Update(static_cast<float>(gameDeltaTime));
    bossFire.Update(static_cast<float>(gameDeltaTime));
}

glm::vec3 CombatView::MuzzleWorld(const PlayerView& player) const
{
    return weapon.MuzzleWorld(player);
}

void CombatView::OnShot(const glm::vec3& muzzle, const glm::vec3& direction)
{
    weapon.OnShot(muzzle, direction);
}

void CombatView::OnDroneShot(const glm::vec3& muzzle, const glm::vec3& direction)
{
    enemyShotEffect.OnDroneShot(muzzle, direction);
}

void CombatView::OnBossFire(const glm::vec3& muzzle, const glm::vec3& direction)
{
    bossFire.OnFire(muzzle, direction);
}

namespace
{
float DebrisAge(const combat::DestructionEffects* destruction, std::size_t slot)
{
    if (!destruction)
        return -1.f;
    const auto& debris = destruction->Debris(slot);
    return debris.active ? debris.age : -1.f;
}
} // namespace

void CombatView::DrawEnemies(const glm::mat4& viewProjection, const CombatViewState& state) const
{
    const auto& eye = state.player.eye;
    if (state.core)
        DrawCoreEnemies(viewProjection, eye, *state.core, &state.destruction);
    else if (!state.boss)
        DrawEncounterEnemies(viewProjection, eye, state.encounter, &state.destruction);
    if (!state.preview)
        return;
    // 문 너머 다음 구역의 적. 파편은 없고 모두 꺼진 밝기로 그린다.
    if (state.preview->IsCore())
        DrawCoreEnemies(viewProjection, eye, state.preview->Core(), nullptr);
    else
        DrawEncounterEnemies(viewProjection, eye, state.preview->Encounter(), nullptr);
}

void CombatView::DrawEncounterEnemies(const glm::mat4& viewProjection, const glm::vec3& eye,
                                      const combat::TurretEncounter& encounter,
                                      const combat::DestructionEffects* destruction) const
{
    const auto& power = encounter.PowerOn();
    if (encounter.IsDroneMode() && encounter.EnemyAlive())
        DrawDrone(viewProjection, encounter.DroneState(), power.Light(0));
    for (std::size_t i = 0; i < encounter.ExtraDrones().size(); ++i)
        DrawDrone(viewProjection, encounter.ExtraDrones()[i], power.Light(1 + i));
    for (std::size_t i = 0; i < encounter.Turrets().size(); ++i)
    {
        const auto& turret = encounter.Turrets()[i];
        const auto& model = turret.Type() == combat::TurretType::Twin ? twinModel : singleModel;
        const auto slot = encounter.TurretSlot(i);
        model.Draw(viewProjection, eye, turret, DebrisAge(destruction, slot), power.Light(slot));
    }
}

void CombatView::DrawCoreEnemies(const glm::mat4& viewProjection, const glm::vec3& eye,
                                 const combat::CoreEncounter& core,
                                 const combat::DestructionEffects* destruction) const
{
    const auto& power = core.PowerOn();
    for (std::size_t i = 0; i < core.Drones().size(); ++i)
        DrawDrone(viewProjection, core.Drones()[i], power.Light(i));
    for (std::size_t i = 0; i < core.Turrets().size(); ++i)
    {
        const auto slot = core.Drones().size() + i;
        const auto& turret = core.Turrets()[i];
        const auto& model = turret.Type() == combat::TurretType::Twin ? twinModel : singleModel;
        model.Draw(viewProjection, eye, turret, DebrisAge(destruction, slot), power.Light(slot));
    }
    const int magneticStage = core.Phase() == combat::MagneticPhase::Warning ? 1
                              : core.Phase() == combat::MagneticPhase::Pulse ? 2 : 0;
    coreView.Draw(viewProjection, eye, core.CoreAlive(), magneticStage,
                  core.PhaseProgress(), core.Config().radius);
}

void CombatView::DrawDrone(const glm::mat4& viewProjection, const combat::DroneBehavior& droneState, float light) const
{
    const combat::DronePhase phase = droneState.Phase();
    if (phase == combat::DronePhase::Destroyed)
        return;
    const bool acquired = phase == combat::DronePhase::Tracking || phase == combat::DronePhase::Warning;
    drone.Draw(viewProjection, droneState.WorldTransform(), acquired, droneState.Armed(), false, light);
}

void CombatView::DrawMidboss(const glm::mat4& projection, const glm::mat4& view,
                             const combat::TurretEncounter& encounter) const
{
    const auto& midboss = encounter.MidbossState();
    if (!midboss.Alive())
        return;
    // 꺼진 동안은 발광 부위가 어둡고, 켜지면서 평소 밝기로 돌아온다.
    const float light = encounter.PowerOn().Light(encounter.MidbossSlot());
    const float awake = (light - combat::PowerOnTuning.dormantLight) / (1.f - combat::PowerOnTuning.dormantLight);
    std::array<float, boss_asset::partCount> glow;
    glow.fill(light);
    glow[boss_asset::part_core_crystal] = awake * (midboss.Phase() == combat::LaserPhase::Firing ? 4.f
        : midboss.Phase() == combat::LaserPhase::Charging ? 1.f + 2.5f * midboss.ChargeProgress()
        : midboss.CoreExposed() ? 2.f : .45f);
    glow[boss_asset::part_turret_warning_L] = .2f * awake;
    glow[boss_asset::part_turret_warning_R] = .2f * awake;
    bossView.DrawModel(projection, view, midboss.Pose(), glow);
}

void CombatView::DrawDroneDebris(const glm::mat4& viewProjection, const CombatViewState& state) const
{
    if (state.boss) return;
    struct DrawPiece
    {
        const combat::EnemyDebris* debris;
        std::size_t piece;
        float depth;
    };
    std::vector<DrawPiece> order;
    const std::size_t count = state.core ? state.core->Drones().size() : 1 + state.encounter.ExtraDrones().size();
    for (std::size_t slot = 0; slot < count; ++slot)
    {
        const auto& debris = state.destruction.Debris(slot);
        if (!debris.active || !debris.drone) continue;
        for (std::size_t i = 0; i < debris.pieces.size(); ++i)
        {
            const auto& piece = debris.pieces[i];
            if (piece.alpha > 0.f)
                order.push_back({&debris, i, (viewProjection * glm::vec4(piece.position, 1)).w});
        }
    }
    // 여러 드론의 투명 파편도 함께 먼 순서로 그린다.
    std::sort(order.begin(), order.end(), [](const DrawPiece& a, const DrawPiece& b) { return a.depth > b.depth; });
    for (const auto& item : order)
        drone.DrawDebris(viewProjection, *item.debris, item.piece);
}

void CombatView::DrawDroneAimLines(const glm::mat4& viewProjection, const CombatViewState& state) const
{
    const glm::vec3& eye = state.player.eye;
    if (state.core)
    {
        for (const combat::DroneBehavior& droneState : state.core->Drones())
            DrawDroneAimLine(viewProjection, eye, droneState);
    }
    else if (!state.boss)
    {
        const auto& encounter = state.encounter;
        if (encounter.IsDroneMode() && encounter.EnemyAlive())
            DrawDroneAimLine(viewProjection, eye, encounter.DroneState());
        for (const combat::DroneBehavior& droneState : encounter.ExtraDrones())
            DrawDroneAimLine(viewProjection, eye, droneState);
    }
}

void CombatView::DrawDroneAimLine(const glm::mat4& viewProjection, const glm::vec3& eye,
                                 const combat::DroneBehavior& droneState) const
{
    if (droneState.Phase() != combat::DronePhase::Warning)
        return;
    const float progress = glm::smoothstep(0.f, 0.1f, droneState.WarningElapsed());
    const float reach = glm::mix(0.12f, 1.f, progress);
    drone.DrawAimLine(viewProjection, droneState.Muzzle(), droneState.AimPoint(), eye, reach);
}

void CombatView::DrawDebugSegment(const glm::mat4& viewProjection, const glm::vec3& start,
                                   const glm::vec3& end, const glm::vec3& color) const
{
    const auto delta = end - start;
    const float length = glm::length(delta);
    if (length < .001f)
        return;

    const auto forward = delta / length;
    const glm::vec3 reference = std::abs(forward.y) < .95f ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
    const auto right = glm::normalize(glm::cross(reference, forward));
    const auto up = glm::cross(forward, right);

    // 기존 큐브를 얇게 늘려 Release에서도 GL 라인 두께에 의존하지 않는다.
    glm::mat4 model(1);
    model[0] = glm::vec4(right * .004f, 0);
    model[1] = glm::vec4(up * .004f, 0);
    model[2] = glm::vec4(delta, 0);
    model[3] = glm::vec4((start + end) * .5f, 1);
    const auto transform = viewProjection * model;
    glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));
    glUniform3fv(colorLocation, 1, glm::value_ptr(color));
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

void CombatView::DrawShotDebug(const glm::mat4& viewProjection, const ShotPath& path) const
{
    const glm::vec3 sightColor(.1f, .95f, 1.f);
    const glm::vec3 muzzleColor(1.f, .42f, .06f);
    glDepthMask(GL_FALSE);
    const auto sightDelta = path.target - path.eye;
    const float sightLength = glm::length(sightDelta);
    if (sightLength > .03f)
    {
        const auto sightDirection = sightDelta / sightLength;
        const auto sightEnd = path.target - sightDirection * .02f;
        DrawDebugSegment(viewProjection, path.eye + sightDirection * .15f, sightEnd, sightColor);
        DrawShotMarker(viewProjection, path.eye, sightEnd, sightColor);
    }

    if (path.canSpawn)
    {
        glm::vec3 end = path.muzzleEnd;
        const auto delta = end - path.muzzle;
        const float length = glm::length(delta);
        if (length > .001f)
        {
            end = path.muzzle + delta * (std::max(0.f, length - .015f) / length);
            DrawDebugSegment(viewProjection, path.muzzle, end, muzzleColor);
            if (glm::distance(end, path.target) > .04f)
                DrawShotMarker(viewProjection, path.eye, end, muzzleColor);
        }
    }
    else
    {
        // 포구가 이미 벽을 넘은 경우 벽의 가까운 면에 차단 위치만 표시한다.
        const auto front = glm::mix(path.muzzleEnd, path.eye, .02f);
        DrawShotMarker(viewProjection, path.eye, front, muzzleColor);
    }
    glDepthMask(GL_TRUE);
}

void CombatView::DrawShotMarker(const glm::mat4& viewProjection, const glm::vec3& eye,
                               const glm::vec3& point, const glm::vec3& color) const
{
    const float distance = glm::length(point - eye);
    const glm::vec3 halfSize(std::clamp(distance * .009f, .007f, .11f));
    DrawBox(viewProjection, point - halfSize, point + halfSize, color);
}

void CombatView::DrawCollisionBoxes(const glm::mat4& viewProjection, const CombatViewState& state) const
{
    if (state.core || state.boss) return;
    const auto& encounter = state.encounter;
    const bool droneMode = encounter.IsDroneMode();
    for (const auto& box : encounter.Colliders())
    {
        if ((box.id >= combat::FixedTurret::BodyId &&
             box.id < combat::FixedTurret::BodyId + 2 * encounter.Turrets().size()) ||
            (state.corridorMode && box.id == 12000) || (droneMode && (box.id == 500 || box.id == 501)) ||
            encounter.IsExtraDroneCollider(box.id) || !box.enabled ||
            (state.corridorMode && box.kind == combat::HitKind::Wall))
        {
            continue;
        }
        const glm::vec3 color = box.id == 500                         ? glm::vec3(0.28f, 0.34f, 0.43f)
                                : box.kind == combat::HitKind::Weapon ? glm::vec3(0.9f, 0.7f, 0.2f)
                                : box.kind == combat::HitKind::Body   ? glm::vec3(0.05f, 0.9f, 0.7f)
                                : box.id == 200                       ? glm::vec3(0.95f, 0.35f, 0.12f)
                                                                      : glm::vec3(0.15f, 0.22f, 0.31f);
        DrawBox(viewProjection, box.minimum, box.maximum, color);
    }
    if (!droneMode && encounter.EnemyAlive())
    {
        DrawBox(viewProjection, {-0.9f, 0, -10.6f}, {0.9f, 0.35f, -9.3f}, {0.25f, 0.3f, 0.4f});

        const auto sensor = encounter.Phase() == combat::TurretPhase::Warning ? glm::vec3(1, 0.15f, 0.1f)
                                                                              : glm::vec3(0.2f, 0.7f, 1);
        DrawBox(viewProjection, {-0.28f, 1.94f, -9.52f}, {0.28f, 2.12f, -9.46f}, sensor);
    }
    // Floor strips make depth and aiming changes visible without extra assets.
    if (!state.corridorMode)
    {
        for (int z = 0; z >= -12; --z)
        {
            DrawBox(viewProjection, {-5, 0.005f, static_cast<float>(z) - 0.015f},
                    {5, 0.012f, static_cast<float>(z) + 0.015f}, {0.23f, 0.35f, 0.44f});
        }
    }
}

void CombatView::DrawBullets(const glm::mat4& projection, const glm::mat4& view,
                             const combat::CombatEncounter& battle) const
{
    const glm::vec3 playerColor(0.48f, 0.90f, 1.0f);
    const glm::vec3 enemyColor(1.0f, 0.15f, 0.08f);
    for (const auto& flight : battle.PlayerFlights())
    {
        bulletView.Draw(projection, view, flight.bullet, playerColor, 0.04125f);
    }
    for (const auto& flight : battle.EnemyFlights())
    {
        const bool turretShot = flight.bulletStyle == combat::BulletStyle::Turret;
        if (turretShot)
            bulletView.DrawTracer(projection, view, flight.bullet, TwinFire);
        else
            bulletView.Draw(projection, view, flight.bullet, enemyColor, 0.04f);
    }
    for (const auto& shard : battle.ImpactShards())
    {
        bulletView.DrawShard(projection, view, shard, shard.enemy ? enemyColor : playerColor);
    }
}

void CombatView::DrawTurretFire(const glm::mat4& projection, const glm::mat4& view,
                                const CombatViewState& state) const
{
    if (state.boss)
        return;
    if (state.core)
    {
        for (const combat::FixedTurret& turret : state.core->Turrets())
            twinFire.Draw(projection, view, turret);
    }
    else
    {
        for (const combat::FixedTurret& turret : state.encounter.Turrets())
            twinFire.Draw(projection, view, turret);
    }
}

void CombatView::DrawWeaponFragments(const glm::mat4& viewProjection, const combat::CombatFeedback& feedback) const
{
    for (const auto& shard : feedback.Shards())
    {
        const float scale = shard.size * (1 - shard.age / shard.lifetime);
        const auto transform =
            viewProjection *
            glm::rotate(glm::translate(glm::mat4(1), shard.position), shard.size * 93 + shard.age * 9,
                        glm::normalize(glm::vec3(1, 0.6f, 0.3f))) *
            glm::scale(glm::mat4(1), glm::vec3(scale * 2, scale, scale));
        glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));
        const glm::vec3 color = shard.size < 0.017f   ? glm::vec3(0.65f, 0.69f, 0.74f)
                                : shard.size < 0.022f ? glm::vec3(0.76f, 0.66f, 0.48f)
                                                      : glm::vec3(0.23f, 0.28f, 0.33f);
        glUniform3fv(colorLocation, 1, glm::value_ptr(color));
        glDrawArrays(GL_TRIANGLES, 0, 36);
    }
}

void CombatView::DrawBox(const glm::mat4& viewProjection, const glm::vec3& minimum, const glm::vec3& maximum,
                          const glm::vec3& color) const
{
    const glm::vec3 center = (minimum + maximum) * 0.5f;
    const glm::vec3 size = maximum - minimum;
    glm::mat4 model = glm::translate(glm::mat4(1), center);
    model = glm::scale(model, size);
    const glm::mat4 transform = viewProjection * model;
    glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));
    glUniform3fv(colorLocation, 1, glm::value_ptr(color));
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

void CombatView::Draw(int width, int height, const CombatViewState& state,
                      const CampaignEnvironment* environment, const Camera* playerCamera,
                      bool showPlayer, float weaponRaise) const
{
    if (state.analysis.Active())
    {
        DrawAnalysis(width, height, state.analysis);
        return;
    }
    glViewport(0, 0, width, height);
    glDisable(GL_FRAMEBUFFER_SRGB);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glClearColor(0.025f, 0.04f, 0.065f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    // 실제 플레이는 프레임워크의 카메라 행렬을 그대로 쓴다. 자체 검사는 기존 시점을 유지한다.
    const bool deathStarted = state.destruction.DeathStarted();
    if (deathStarted)
    {
        playerCamera = nullptr;
    }
    const glm::mat4 projection = playerCamera
        ? playerCamera->projection
        : glm::perspective(glm::radians(state.player.verticalFovDegrees),
                           static_cast<float>(width) / height, 0.05f, 80.0f);
    glm::mat4 view = playerCamera ? playerCamera->view : state.player.ViewMatrix();
    if (!deathStarted && weapon.Recoil() > 0.001f)
    {
        // 사격 반동: 화면만 살짝 위로 튀었다가 돌아온다. 조준과 피격 판정은 바꾸지 않는다.
        // 카메라를 위로 a만큼 들면 뷰 행렬은 앞에 X축 -a 회전이 곱해진다.
        view = glm::rotate(glm::mat4(1), -glm::radians(0.45f) * weapon.Recoil(), glm::vec3(1, 0, 0)) * view;
    }
    const glm::mat4 scene = projection * view;
    const auto& eye = playerCamera ? playerCamera->camPos : state.player.eye;
    if (state.boss)
    {
        bossView.Draw(projection, view, eye, *state.boss);
    }
    else if (environment)
    {
        const float entryDoorProgress = state.corridorMode ? state.encounter.DoorProgress() : 0.f;
        environment->DrawBattle(scene, eye, state.stage, entryDoorProgress, state.doors);
    }
    if (state.corridorMode)
    {
        terminalRenderer.Begin(eye, {0.45f, 0.9f, 0.7f}, {1, 1, 1}, 3, 0.3f);
        terminalRenderer.Draw(terminalMeshes, scene, glm::translate(glm::mat4(1), state.terminalPosition));
    }
    DrawEnemies(scene, state);
    const auto& midboss = state.encounter.MidbossState();
    if (state.stage == CampaignStage::Interlock)
        DrawMidboss(projection, view, state.encounter);
    if (state.preview && !state.preview->IsCore())
        DrawMidboss(projection, view, state.preview->Encounter());
    DrawBullets(projection, view, state.battle);
    glUseProgram(program);
    glUniform1f(opacityLocation, 1);
    glBindVertexArray(vao);
    DrawCollisionBoxes(scene, state);
    DrawWeaponFragments(scene, state.feedback);
    if (state.shotDebug)
        DrawShotDebug(scene, *state.shotDebug);
    glBindVertexArray(0);
    glUseProgram(0);
    const auto& inventory = state.battle.Inventory();
    for (const auto& drop : inventory.Drops())
    {
        weapon.DrawWorld(projection, view, drop.position);
    }
    // 불투명 월드 물체를 먼저 그린 뒤, 파편과 조준선을 합성한다.
    DrawDroneDebris(scene, state);
    DrawDroneAimLines(scene, state);
    enemyShotEffect.Draw(scene);
    if (state.stage == CampaignStage::Interlock && !deathStarted)
        midbossView.DrawBeam(scene, eye, midboss);
    bossFire.Draw(scene);
    bulletView.DrawTrails(projection, view, eye, state.battle);
    DrawTurretFire(projection, view, state);
    if (!deathStarted)
    {
        // 마지막 발로 총이 파손되면 발사 위치에서 섬광을 그린다.
        weapon.DrawWorldEffects(projection, view, !inventory.Armed());
    }
    if (inventory.Armed() && weaponRaise > 0.f)
    {
        weapon.Draw(static_cast<float>(width) / height, showPlayer && !deathStarted, weaponRaise);
    }
    if (!showPlayer)
        return;
    // Crisp centre crosshair drawn in framebuffer pixels.
    glEnable(GL_SCISSOR_TEST);
    glClearColor(0.95f, 1, 0.7f, 1);
    glScissor(width / 2 - 8, height / 2 - 1, 17, 3);
    glClear(GL_COLOR_BUFFER_BIT);
    glScissor(width / 2 - 1, height / 2 - 8, 3, 17);
    glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);
    DrawDamageFeedback(width, height, state.feedback.DamageStrength());
    // 레이저가 플레이어를 겨누면 화면 가장자리가 연한 붉은색으로 물든다.
    if (!deathStarted)
        targetVignette.Draw(static_cast<float>(width) / height);
    if (state.destruction.DeathPlaying())
    {
        deathView.Draw(state.destruction.DeathProgress(), static_cast<float>(width) / height);
    }
}

void CombatView::DrawDamageFeedback(int width, int height, float strength) const
{
    if (strength <= 0)
    {
        return;
    }
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(program);
    glBindVertexArray(vao);
    const glm::vec3 red(1, 0.025f, 0.045f);
    glUniform3fv(colorLocation, 1, glm::value_ptr(red));
    const auto rectangle = [&](float x, float y, float w, float h)
    {
        const auto transform =
            glm::scale(glm::translate(glm::mat4(1), glm::vec3(x, y, 0)), glm::vec3(w, h, 1));
        glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));
        glDrawArrays(GL_TRIANGLES, 0, 6);
    };
    for (int band = 0; band < 6; ++band)
    {
        const float inset = static_cast<float>(band) * 0.018f, span = 2 - 2 * inset;
        glUniform1f(opacityLocation, strength * (0.7f - static_cast<float>(band) * 0.1f));
        rectangle(-1 + inset + 0.009f, 0, 0.018f, span);
        rectangle(1 - inset - 0.009f, 0, 0.018f, span);
        rectangle(0, -1 + inset + 0.009f, span - 0.036f, 0.018f);
        rectangle(0, 1 - inset - 0.009f, span - 0.036f, 0.018f);
    }
    glUniform1f(opacityLocation, 1);
    glBindVertexArray(0);
    glUseProgram(0);
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

void CombatView::DrawAnalysis(int width, int height, const combat::AnalysisSession& analysis) const
{
    glViewport(0, 0, width, height);
    glDisable(GL_FRAMEBUFFER_SRGB);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_CULL_FACE);
    glClearColor(0.025f, 0.027f, 0.03f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    const glm::vec3 eye = analysis.EyePosition();
    const auto viewProjection =
        glm::perspective(glm::radians(analysis.FieldOfView()), static_cast<float>(width) / height, 0.05f, 30.0f) *
        glm::lookAt(eye, glm::vec3(0), glm::vec3(0, 1, 0));
    drone.Draw(viewProjection, glm::mat4(1), false, true, true);
}

void CombatView::Clear()
{
    bossView.Clear();
    midbossView.Clear();
    coreView.Clear();
    singleModel.Clear();
    twinModel.Clear();
    twinFire.Clear();
    ClearDrawMeshes(terminalMeshes);
    deathView.Clear();
    enemyShotEffect.Clear();
    bossFire.Clear();
    targetVignette.Clear();
    drone.Clear();
    terminalRenderer.Clear();
    weapon.Clear();
    bulletView.Clear();
    if (vbo)
    {
        glDeleteBuffers(1, &vbo);
    }
    if (vao)
    {
        glDeleteVertexArrays(1, &vao);
    }
    if (program)
    {
        glDeleteProgram(program);
    }
    vbo = vao = program = 0;
}

} // namespace aegis
