// 전투 장면에서 일어난 일을 효과음 요청으로 모은다. 소리는 내지 않고 GameScene이 가져가 재생한다.
// 매 프레임 상태를 다시 울리지 않도록, 기록(발사·충돌·켜짐)과 상태가 바뀐 순간만 요청으로 만든다.
#include "combat_scene.h"
#include <algorithm>

namespace aegis
{
using audio::SoundId;

void CombatScene::PushSound(SoundId id)
{
    sounds.push_back({id, {}, false});
}

void CombatScene::PushSound(SoundId id, const glm::vec3& position)
{
    sounds.push_back({id, position, true});
}

void CombatScene::RememberSoundStates()
{
    const auto& midboss = encounter.MidbossState();
    midbossPhase = midboss.Phase();
    midbossAlive = midboss.Alive();
    corePhase = core.Phase();
    for (std::size_t i = 0; i < campaignDoors.size(); ++i)
        doorStates[i] = campaignDoors[i].State();
    lastBursts = destruction.Bursts();
    sounds.clear();
}

void CombatScene::CollectSounds()
{
    for (const glm::vec3& position : activeBattle->TakeDroneLockOns())
        PushSound(SoundId::DroneLockOn, position);
    for (const auto& shot : activeBattle->TakeTurretShots())
        PushSound(SoundId::TurretShot, shot.origin);
    for (const auto& position : activeBattle->TakeImpacts())
        PushSound(SoundId::BulletImpact, position);
    for (const auto& position : activeBattle->TakePoweredOn())
        PushSound(SoundId::EnemyPowerOn, position);

    // 중간 보스: 충전을 시작할 때, 코어가 열릴 때(냉각), 쓰러질 때.
    const auto& midboss = encounter.MidbossState();
    if (activeBattle == &encounter && midboss.Enabled())
    {
        const auto phase = midboss.Phase();
        if (midboss.Alive() && phase != midbossPhase)
        {
            if (phase == combat::LaserPhase::Charging)
                PushSound(SoundId::MidbossCharge, midboss.Position());
            else if (phase == combat::LaserPhase::Cooling)
                PushSound(SoundId::MidbossCoreOpen, midboss.Position());
        }
        if (midbossAlive && !midboss.Alive())
            PushSound(SoundId::MidbossDestroyed, midboss.Position());
    }
    midbossPhase = midboss.Phase();
    midbossAlive = midboss.Alive();

    // 코어가 부서진 순간. 자기장 파동은 TakeBossShots에서 따로 울린다.
    if (IsCoreMode() && core.Phase() != corePhase && core.Phase() == combat::MagneticPhase::Defeated)
    {
        PushSound(SoundId::CoreDestroyed);
        PushSound(SoundId::CoreDestroyedBoom);
    }
    corePhase = core.Phase();

    for (std::size_t i = 0; i < campaignDoors.size(); ++i)
    {
        const auto state = campaignDoors[i].State();
        if (state != doorStates[i] && state == DoorState::Opening)
            PushSound(SoundId::DoorOpen, glm::vec3(campaignDoors[i].PanelModel(0)[3]));
        doorStates[i] = state;
    }

    // 새로 생긴 파편 수만큼, 가장 최근에 생긴 파편 자리에서 파괴음을 낸다.
    int fresh = destruction.Bursts() - lastBursts;
    lastBursts = destruction.Bursts();
    std::vector<std::size_t> slots;
    for (std::size_t slot = 0; slot < destruction.EnemyCount(); ++slot)
    {
        if (destruction.Debris(slot).active)
            slots.push_back(slot);
    }
    std::sort(slots.begin(), slots.end(), [&](std::size_t a, std::size_t b)
              { return destruction.Debris(a).age < destruction.Debris(b).age; });
    for (std::size_t i = 0; i < slots.size() && fresh > 0; ++i, --fresh)
    {
        const auto& debris = destruction.Debris(slots[i]);
        PushSound(debris.drone ? SoundId::DroneDestroyed : SoundId::TurretDestroyed, glm::vec3(debris.world[3]));
    }
}

std::vector<audio::LoopSource> CombatScene::LoopSources() const
{
    std::vector<audio::LoopSource> loops;
    if (BattleResult() == combat::EncounterResult::Failed || IsBossMode())
        return loops;
    // 켜짐 자리 번호: 기본(또는 호위) 드론이 앞 번호를 쓴다(StartPowerOn과 같은 순서).
    const auto& power = activeBattle->PowerOn();
    const auto addDrone = [&](const combat::DroneBehavior& drone, int slot)
    {
        if (drone.Phase() != combat::DronePhase::Destroyed && power.Awake(static_cast<std::size_t>(slot)))
            loops.push_back({SoundId::DroneHoverLoop, slot, glm::vec3(drone.WorldTransform()[3])});
    };
    if (IsCoreMode())
    {
        int slot = 0;
        for (const auto& drone : core.Drones())
            addDrone(drone, slot++);
        return loops;
    }
    if (IsDroneMode() && encounter.EnemyAlive())
        addDrone(encounter.DroneState(), 0);
    int slot = 1;
    for (const auto& drone : encounter.ExtraDrones())
        addDrone(drone, slot++);
    const auto& midboss = encounter.MidbossState();
    if (midboss.Alive() && midboss.Phase() == combat::LaserPhase::Firing)
        loops.push_back({SoundId::MidbossBeamLoop, 0, midboss.Position()});
    return loops;
}
} // namespace aegis
