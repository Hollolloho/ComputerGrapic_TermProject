// 소리 표. 파일 출처와 라이선스는 asset/audio/CREDITS.txt에 적는다.
#include "sound_table.h"
#include <array>
#include <cstddef>

namespace aegis::audio
{
namespace
{
using enum SoundId;
// 순서는 SoundId와 같아야 한다(FindSound가 번호로 찾는다).
const std::array<SoundEntry, static_cast<std::size_t>(Count)> Sounds{{
    //  id                 path                                     vol   jitter max  interval loop   spatial bus
    {PlayerShot,         GunCandidates[DefaultGunCandidate],        .90f, .05f, 3, .05f, false, false, SoundBus::Sfx},
    {DryFire,            "asset/audio/sfx/click_003.ogg",           .90f, .00f, 1, .15f, false, false, SoundBus::Sfx},
    {WeaponPickup,       "asset/audio/sfx/confirmation_001.ogg",    .70f, .00f, 1, .10f, false, false, SoundBus::Sfx},
    {WeaponDrop,         "asset/audio/sfx/drop_002.ogg",            .70f, .00f, 1, .10f, false, false, SoundBus::Sfx},
    {WeaponBreak,        "asset/audio/sfx/glass_002.ogg",           .90f, .00f, 1, .10f, false, false, SoundBus::Sfx},
    {FootstepLeft,       "asset/audio/sfx/footstep_concrete_000.ogg", .55f, .04f, 2, .08f, false, false, SoundBus::Sfx},
    {FootstepRight,      "asset/audio/sfx/footstep_concrete_001.ogg", .55f, .04f, 2, .08f, false, false, SoundBus::Sfx},
    {DroneShot,          "asset/audio/sfx/aegis_drone_tuned.wav",   .70f, .08f, 4, .03f, false, true,  SoundBus::Sfx},
    {DroneLockOn,        "asset/audio/sfx/aegis_drone_lock_on.wav", .85f, .00f, 8, .00f, false, true,  SoundBus::Sfx},
    {TurretShot,         "asset/audio/sfx/laserLarge_000.ogg",      .75f, .06f, 4, .03f, false, true,  SoundBus::Sfx},
    {TurretAimWarning,   nullptr, 0, 0, 0, 0, false, true, SoundBus::Sfx}, // no sound yet: 짧은 조준 경고음이 팩에 없다
    {EnemyPowerOn,       "asset/audio/sfx/forceField_001.ogg",      .55f, .06f, 4, .08f, false, true,  SoundBus::Sfx},
    {DroneDestroyed,     "asset/audio/sfx/explosionCrunch_000.ogg", .90f, .06f, 3, .02f, false, true,  SoundBus::Sfx},
    {TurretDestroyed,    "asset/audio/sfx/explosionCrunch_002.ogg", .90f, .06f, 3, .02f, false, true,  SoundBus::Sfx},
    {DroneHoverLoop,     "asset/audio/sfx/spaceEngineSmall_000.ogg",.30f, .00f, 4, .00f, true,  true,  SoundBus::Sfx},
    {TurretServoLoop,    nullptr, 0, 0, 0, 0, true, true, SoundBus::Sfx}, // no sound yet: 포탑 회전 모터 소리가 팩에 없다
    {MidbossCharge,      "asset/audio/sfx/forceField_002.ogg",      .85f, .00f, 1, .50f, false, true,  SoundBus::Sfx},
    {MidbossBeamLoop,    "asset/audio/sfx/thrusterFire_000.ogg",    .70f, .00f, 1, .00f, true,  true,  SoundBus::Sfx},
    {MidbossCoreOpen,    "asset/audio/sfx/doorOpen_000.ogg",        .90f, .00f, 1, .50f, false, true,  SoundBus::Sfx},
    {MidbossDestroyed,   "asset/audio/sfx/explosionCrunch_004.ogg", 1.0f, .00f, 1, .50f, false, true,  SoundBus::Sfx},
    {CorePulse,          "asset/audio/sfx/forceField_000.ogg",      .85f, .00f, 1, .50f, false, false, SoundBus::Sfx},
    {CorePulseBoom,      "asset/audio/sfx/lowFrequency_explosion_000.ogg", .80f, .00f, 1, .50f, false, false, SoundBus::Sfx},
    {CoreDestroyed,      "asset/audio/sfx/explosionCrunch_004.ogg", 1.0f, .00f, 1, .50f, false, false, SoundBus::Sfx},
    {CoreDestroyedBoom,  "asset/audio/sfx/lowFrequency_explosion_001.ogg", 1.0f, .00f, 1, .50f, false, false, SoundBus::Sfx},
    {BulletImpact,       "asset/audio/sfx/impactMetal_000.ogg",     .50f, .10f, 4, .03f, false, true,  SoundBus::Sfx},
    {PlayerHit,          "asset/audio/sfx/impactMetal_003.ogg",     .90f, .05f, 1, .25f, false, false, SoundBus::Sfx},
    {PlayerDeath,        "asset/audio/sfx/lowFrequency_explosion_000.ogg", 1.0f, .00f, 1, .50f, false, false, SoundBus::Sfx},
    {DoorOpen,           "asset/audio/sfx/doorOpen_001.ogg",        .80f, .00f, 2, .20f, false, true,  SoundBus::Sfx},
    {Warning,            "asset/audio/sfx/error_006.ogg",           .60f, .00f, 1, .25f, false, false, SoundBus::Sfx},
    {UiMove,             "asset/audio/candidates/hover_1.wav",      .80f, .00f, 2, .03f, false, false, SoundBus::Ui},
    {UiSelect,           "asset/audio/candidates/click_1.wav",      .90f, .00f, 2, .05f, false, false, SoundBus::Ui},
    {UiBack,             "asset/audio/candidates/click_1.wav",      .80f, .00f, 2, .05f, false, false, SoundBus::Ui},
    {UiSliderTick,       "asset/audio/candidates/hover_1.wav",      .70f, .00f, 2, .04f, false, false, SoundBus::Ui},
    {UiPause,            "asset/audio/candidates/click_1.wav",      .90f, .00f, 1, .10f, false, false, SoundBus::Ui},
}};

const std::array<MusicEntry, static_cast<std::size_t>(MusicId::Count)> Music{{
    {MusicId::None,      nullptr,                                          0.f,  false, MusicId::None},
    {MusicId::Title,     "asset/audio/bgm/pondering_the_cosmos.mp3",       .60f, true,  MusicId::None},
    {MusicId::Explore,   "asset/audio/bgm/bilwe.mp3",                      .55f, true,  MusicId::None},
    {MusicId::Combat,    "asset/audio/bgm/tecnological_messup_v2.ogg",     .50f, true,  MusicId::None},
    {MusicId::BossIntro, "asset/audio/bgm/boss_battle_9_metal_opening.wav",.50f, false, MusicId::BossLoop},
    {MusicId::BossLoop,  "asset/audio/bgm/boss_battle_9_metal_loop.wav",   .50f, true,  MusicId::None},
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
