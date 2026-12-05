// 소리 표. 파일 출처와 라이선스는 asset/audio/CREDITS.txt에 적는다.
#include "sound_table.h"
#include <array>
#include <cstddef>

namespace aegis::audio
{
namespace
{
using enum SoundId;

SoundEntry SilentSound(SoundId id)
{
    return {id, nullptr, 0.f, 0.f, 0, 0.f, false, false, SoundBus::Sfx};
}

// 게임에서는 총성과 발소리만 재생한다. 나머지는 파일을 읽지 않는다.
// 순서는 SoundId와 같아야 한다(FindSound가 번호로 찾는다).
const std::array<SoundEntry, static_cast<std::size_t>(Count)> Sounds{{
    //  id                 path                                     vol   jitter max  interval loop   spatial bus
    {PlayerShot,         GunCandidates[DefaultGunCandidate],        .90f, .05f, 3, .05f, false, false, SoundBus::Sfx},
    SilentSound(DryFire),
    SilentSound(WeaponPickup),
    SilentSound(WeaponDrop),
    SilentSound(WeaponBreak),
    {FootstepLeft,       "asset/audio/sfx/footstep_concrete_000.ogg", .55f, .04f, 2, .08f, false, false, SoundBus::Sfx},
    {FootstepRight,      "asset/audio/sfx/footstep_concrete_001.ogg", .55f, .04f, 2, .08f, false, false, SoundBus::Sfx},
    {DroneShot,          "asset/audio/sfx/aegis_drone_tuned.wav",   .70f, .08f, 4, .03f, false, true,  SoundBus::Sfx},
    SilentSound(DroneLockOn),
    {TurretShot,         "asset/audio/sfx/aegis_turret_recorded.wav", .75f, .06f, 4, .03f, false, true, SoundBus::Sfx},
    SilentSound(TurretAimWarning),
    SilentSound(EnemyPowerOn),
    SilentSound(DroneHoverLoop),
    SilentSound(TurretServoLoop),
    SilentSound(MidbossCharge),
    SilentSound(MidbossBeamLoop),
    SilentSound(MidbossCoreOpen),
    SilentSound(MidbossDestroyed),
    SilentSound(CorePulseBoom),
    SilentSound(CoreDestroyed),
    SilentSound(CoreDestroyedBoom),
    SilentSound(BulletImpact),
    SilentSound(PlayerHit),
    SilentSound(PlayerDeath),
    SilentSound(DoorOpen),
    SilentSound(Warning),
    SilentSound(UiMove),
    SilentSound(UiSelect),
    SilentSound(UiBack),
    SilentSound(UiSliderTick),
    SilentSound(UiPause),
}};

const std::array<MusicEntry, static_cast<std::size_t>(MusicId::Count)> Music{{
    {MusicId::None, nullptr, 0.f, false, MusicId::None},
    {MusicId::Title, nullptr, 0.f, false, MusicId::None},
    {MusicId::Explore, nullptr, 0.f, false, MusicId::None},
    {MusicId::Combat, nullptr, 0.f, false, MusicId::None},
    {MusicId::BossIntro, nullptr, 0.f, false, MusicId::None},
    {MusicId::BossLoop, nullptr, 0.f, false, MusicId::None},
}};
} // namespace

const SoundEntry& FindSound(SoundId id)
{
    return Sounds[static_cast<std::size_t>(id)];
}

const MusicEntry& FindMusic(MusicId id)
{
    return Music[static_cast<std::size_t>(id)];
}
} // namespace aegis::audio
