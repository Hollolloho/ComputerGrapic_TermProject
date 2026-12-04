// miniaudio로 효과음·배경음을 재생한다. 소리 장치가 없거나 파일이 없어도 게임은 소리 없이 계속 돈다.
#pragma once

#include "sound_table.h"
#include <array>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <vector>

namespace aegis::audio
{
// 반복음(드론 비행음, 중간 보스 빔)을 가리키는 번호. 0은 없음.
using LoopHandle = int;
inline constexpr LoopHandle NoLoop = 0;

class AudioSystem
{
public:
    AudioSystem();
    ~AudioSystem();
    AudioSystem(const AudioSystem&) = delete;
    AudioSystem& operator=(const AudioSystem&) = delete;

    // useDevice가 false면 소리 장치 없이 엔진만 만든다(헤드리스 검사용).
    bool Init(const std::filesystem::path& projectDirectory, bool useDevice = true);
    void Shutdown();
    bool Available() const;

    // 설정 화면의 최종 음량(마스터 × 배경음/효과음)을 그대로 넣는다. 매 프레임 불러도 된다.
    void SetVolumes(float sfxVolume, float bgmVolume);
    // 일시정지 중에는 효과음을 멈추고 배경음을 줄인다. 메뉴 소리(Ui)는 계속 들린다.
    void SetPaused(bool paused);
    void SetListener(const glm::vec3& eye, const glm::vec3& forward);

    bool Play(SoundId id);
    bool Play(SoundId id, const glm::vec3& position);
    bool Play(const SoundEvent& event);

    LoopHandle StartLoop(SoundId id, const glm::vec3& position);
    void MoveLoop(LoopHandle handle, const glm::vec3& position);
    void StopLoop(LoopHandle handle);
    // 이번 프레임에 울려야 하는 반복음 전체를 넘긴다. 새로 생긴 것은 켜고, 있던 것은 옮기고, 사라진 것은 끈다.
    // 적이 쓰러지거나 꺼지면 목록에서 빠지므로 반복음이 개체의 수명을 따른다.
    void SyncLoops(const std::vector<LoopSource>& sources);
    // 구역을 바꾸거나 다시 시작할 때 울리던 효과음과 반복음을 모두 끈다(배경음은 그대로).
    void StopEffects();
    // 표의 파일 대신 다른 파일로 그 소리를 다시 읽는다(후보 비교용). 실패하면 소리 없이 둔다.
    bool ReplaceSound(SoundId id, const char* path);

    // 같은 곡을 다시 요청하면 아무것도 하지 않는다. 다른 곡이면 겹쳐 넘어간다.
    void PlayMusic(MusicId id);
    // 실제 시간으로 시계를 진행하고, 끝난 소리를 정리하고, 도입부가 끝나면 반복부로 넘긴다.
    void Update(float realDeltaTime);

    // 확인용 수치
    int PlayCount(SoundId id) const;
    int ActiveVoices(SoundId id) const;
    int ActiveLoops() const;
    int MissingFiles() const;
    MusicId CurrentMusic() const;

private:
    bool Play(SoundId id, const glm::vec3* position);

    struct Impl;
    std::unique_ptr<Impl> impl;
    std::array<int, static_cast<std::size_t>(SoundId::Count)> playCounts{};
};
} // namespace aegis::audio
