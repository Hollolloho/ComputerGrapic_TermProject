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

// 효과음은 총성과 발소리만 재생한다. 나머지는 파일을 읽지 않는다.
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

// 원본마다 다른 음량을 맞추고 전투에서는 발소리와 총성이 들리도록 배경음을 낮춘다.
const std::array<MusicEntry, static_cast<std::size_t>(MusicId::Count)> Music{{
    {MusicId::None,        nullptr,                                0.f,  false, MusicId::None},
    {MusicId::Title,       "asset/audio/bgm/aegis_title.mp3",       .60f, true,  MusicId::None},
    {MusicId::Explore,     "asset/audio/bgm/aegis_briefing.mp3",    .45f, true,  MusicId::None},
    {MusicId::Combat,      "asset/audio/bgm/aegis_corridor.mp3",    .36f, true,  MusicId::None},
    {MusicId::Interlock,   "asset/audio/bgm/aegis_interlock.mp3",   .09f, true,  MusicId::None},
    {MusicId::Maintenance, "asset/audio/bgm/aegis_maintenance.mp3", .13f, true,  MusicId::None},
    {MusicId::BossIntro,   "asset/audio/bgm/aegis_core_intro.mp3",  .30f, false, MusicId::BossLoop},
    {MusicId::BossLoop,    "asset/audio/bgm/aegis_core_loop.mp3",   .10f, true,  MusicId::None},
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
