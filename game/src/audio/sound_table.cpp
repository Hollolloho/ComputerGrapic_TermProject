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

// SilentSound로 등록한 효과음은 파일을 읽지 않는다.
// 순서는 SoundId와 같아야 한다(FindSound가 번호로 찾는다).
const std::array<SoundEntry, static_cast<std::size_t>(Count)> Sounds{{
    //  id                 path                                     vol   jitter max  interval loop   spatial bus
    {PlayerShot,         GunCandidates[DefaultGunCandidate],        .78f, .03f, 3, .05f, false, false, SoundBus::Sfx},
    SilentSound(DryFire),
    SilentSound(WeaponPickup),
    SilentSound(WeaponDrop),
    SilentSound(WeaponBreak),
    {FootstepLeft,       "asset/audio/sfx/footstep_concrete_000.ogg", .55f, .04f, 2, .08f, false, false, SoundBus::Sfx},
    {FootstepRight,      "asset/audio/sfx/footstep_concrete_001.ogg", .55f, .04f, 2, .08f, false, false, SoundBus::Sfx},
    {DroneShot,          "asset/audio/sfx/aegis_el_drone_shot.wav",  .72f, .04f, 4, .03f, false, true,  SoundBus::Sfx},
    {DroneLockOn,        "asset/audio/sfx/aegis_el_drone_lockon.wav", .52f, 0.f, 3, .05f, false, true,  SoundBus::Sfx},
    {TurretShot,         "asset/audio/sfx/aegis_el_turret_shot.wav", .60f, .03f, 4, .03f, false, true,  SoundBus::Sfx},
    SilentSound(TurretAimWarning),
    SilentSound(EnemyPowerOn),
    SilentSound(DroneHoverLoop),
    SilentSound(TurretServoLoop),
    {MidbossCharge,      "asset/audio/sfx/aegis_el_midboss_charge.wav", .60f, 0.f, 1, 0.f, false, true, SoundBus::Sfx},
    {MidbossBeamLoop,    "asset/audio/sfx/aegis_el_midboss_beam.wav", .25f, 0.f, 1, 0.f, true, true, SoundBus::Sfx},
    SilentSound(MidbossCoreOpen),
    SilentSound(MidbossDestroyed),
    {CorePulse,          "asset/audio/sfx/aegis_el_core_pulse.wav", .85f, 0.f, 1, 0.f, false, true, SoundBus::Sfx},
    SilentSound(CoreDestroyed),
    SilentSound(CoreDestroyedBoom),
    SilentSound(BulletImpact),
    SilentSound(PlayerHit),
    SilentSound(PlayerDeath),
    {DoorOpen,           "asset/audio/sfx/aegis_el_door_open.wav",   .55f, 0.f, 2, .05f, false, true,  SoundBus::Sfx},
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
