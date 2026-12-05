// 게임에서 쓰는 효과음·배경음의 파일, 기본 음량, 반복 여부와 거리 감쇠 값을 한곳에 모은다.
// 호출하는 쪽은 SoundId·MusicId만 넘기고 숫자는 이 표에서만 고친다.
#pragma once

#include <glm/vec3.hpp>

namespace aegis::audio
{
enum class SoundId
{
    // 플레이어 무기
    PlayerShot,
    DryFire,
    WeaponPickup,
    WeaponDrop,
    WeaponBreak,
    // 플레이어 발소리(왼발·오른발 번갈아)
    FootstepLeft,
    FootstepRight,
    // 적
    DroneShot,
    DroneLockOn,
    TurretShot,
    TurretAimWarning,
    EnemyPowerOn,
    DroneDestroyed,
    TurretDestroyed,
    DroneHoverLoop,
    TurretServoLoop,
    // 중간 보스·코어
    MidbossCharge,
    MidbossBeamLoop,
    MidbossCoreOpen,
    MidbossDestroyed,
    CorePulse,
    CorePulseBoom,
    CoreDestroyed,
    CoreDestroyedBoom,
    // 충돌·피해
    BulletImpact,
    PlayerHit,
    PlayerDeath,
    // 환경
    DoorOpen,
    Warning,
    // 메뉴
    UiMove,
    UiSelect,
    UiBack,
    UiSliderTick,
    UiPause,
    Count
};

enum class MusicId
{
    None,
    Title,
    Explore,
    Combat,
    BossIntro,
    BossLoop,
    Count
};

// 효과음이 따르는 묶음. Ui는 일시정지 중에도 들리고, Sfx는 일시정지하면 멈춘다.
enum class SoundBus
{
    Sfx,
    Ui
};

struct SoundEntry
{
    SoundId id;
    const char* path; // asset/audio 아래 경로. nullptr이면 아직 맞는 소리가 없다.
    float volume; // 0~1 기본 음량(설정 음량을 곱하기 전)
    float pitchJitter; // 재생마다 음높이를 ±이 비율 안에서 바꾼다(0 = 그대로)
    int maxInstances; // 동시에 울릴 수 있는 수. 넘으면 가장 오래된 소리를 다시 쓴다.
    float minInterval; // 같은 소리를 다시 울리기까지 최소 간격(초, 실제 시간)
    bool loop;
    bool spatial; // 위치에 따라 거리 감쇠와 좌우 소리를 준다
    SoundBus bus;
};

struct MusicEntry
{
    MusicId id;
    const char* path;
    float volume;
    bool loop;
    MusicId next; // 끝나면 이어서 틀 곡(도입부 → 반복부). 없으면 None.
};

struct AudioTuning
{
    float musicFadeSeconds; // 배경음을 바꿀 때 서로 겹쳐 넘어가는 시간
    float pausedMusicVolume; // 일시정지·설정 화면에서 배경음을 줄이는 배율
    float minDistance; // 이 거리 안에서는 줄지 않는다(m)
    float maxDistance; // 이 거리부터 더 줄지 않는다(m)
    float rolloff; // 거리 감쇠 세기
    float loopFadeSeconds; // 반복음을 끌 때 줄어드는 시간
};

inline const AudioTuning AudioTuningValues{
    .musicFadeSeconds = 1.5f,
    .pausedMusicVolume = .45f,
    .minDistance = 2.f,
    .maxDistance = 40.f,
    .rolloff = 1.f,
    .loopFadeSeconds = .25f,
};

// 게임 장면이 한 프레임 동안 모은 효과음 요청. spatial이 false면 position은 쓰지 않는다.
struct SoundEvent
{
    SoundId id;
    glm::vec3 position{};
    bool spatial{};
};

// 지금 울려야 하는 반복음 하나. 같은 (id, key)가 다음 프레임에도 있으면 계속 울리고 위치만 옮긴다.
struct LoopSource
{
    SoundId id;
    int key; // 같은 종류 안에서 개체를 구분하는 번호(적 자리 번호 등)
    glm::vec3 position{};
};

// 구역별 배경음. CampaignStage 순서(입구, 복도, 연동실, 정비 복도, 코어실)와 같다.
// 입구까지 음악을 재생하고, 첫 복도부터는 전투 효과음으로 진행한다.
inline constexpr MusicId StageMusic[] = {
    MusicId::Explore,
    MusicId::None,
    MusicId::None,
    MusicId::None,
    MusicId::None,
};

// 귀로 고르는 임시 후보(디버그). 게임 중 F5는 권총음, F6은 메뉴 클릭음(선택·뒤로·일시정지)과
// 호버음(초점 이동·슬라이더 눈금)을 다음 후보로 바꾼다. 고른 뒤에는 이 목록과 candidates 폴더를 정리한다.
inline constexpr const char* GunCandidates[] = {
    "asset/audio/candidates/gun_1.wav", "asset/audio/candidates/gun_2.wav", "asset/audio/candidates/gun_3.wav",
    "asset/audio/candidates/gun_4.wav", "asset/audio/candidates/gun_5.wav", "asset/audio/candidates/gun_6.wav",
    "asset/audio/sfx/aegis_pistol_tuned.wav",
};
inline constexpr const char* ClickCandidates[] = {
    "asset/audio/candidates/click_1.wav", "asset/audio/candidates/click_2.wav", "asset/audio/candidates/click_3.wav",
    "asset/audio/candidates/click_4.wav", "asset/audio/candidates/click_5.wav", "asset/audio/candidates/click_6.wav",
};
inline constexpr const char* HoverCandidates[] = {
    "asset/audio/candidates/hover_1.wav", "asset/audio/candidates/hover_2.wav", "asset/audio/candidates/hover_3.wav",
    "asset/audio/candidates/hover_4.wav", "asset/audio/candidates/hover_5.wav", "asset/audio/candidates/hover_6.wav",
};
inline constexpr int DefaultGunCandidate = 6; // AEGIS용으로 조정한 권총 실녹음
inline constexpr int DefaultClickCandidate = 0; // click_1·hover_1: 표의 메뉴 소리와 같다
inline constexpr SoundId ClickCandidateSounds[] = {SoundId::UiSelect, SoundId::UiBack, SoundId::UiPause};
inline constexpr SoundId HoverCandidateSounds[] = {SoundId::UiMove, SoundId::UiSliderTick};
inline constexpr float AuditionLabelSeconds = 2.5f; // 바꾼 후보 번호를 화면에 보여 주는 시간

const SoundEntry& FindSound(SoundId id);
const MusicEntry& FindMusic(MusicId id);
} // namespace aegis::audio
