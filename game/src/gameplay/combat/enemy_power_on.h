// 다음 구역에 들어서면 꺼져 있던 적이 가까운 순서로 하나씩 켜진다.
// 켜지는 동안에는 조준·발사·이동을 하지 않고(경고 레이저도 없음), 다 켜진 뒤 평소처럼 움직인다.
#pragma once

#include <glm/vec3.hpp>
#include <span>
#include <utility>
#include <vector>

namespace aegis::combat
{
struct PowerOnSettings
{
    float firstDelay; // 문을 넘은 뒤 첫 적이 켜지기 시작할 때까지(초)
    float stagger; // 다음 적이 켜지기 시작할 때까지의 간격(초)
    float rampSeconds; // 꺼진 밝기에서 평소 밝기까지 켜지는 시간(초). 다 켜져야 움직인다.
    float dormantLight; // 꺼진 상태의 밝기 배율(1 = 평소)
};

// 사각방(적 9) 기준 마지막 적이 .35 + 8 × .2 + .45 = 2.4초에 움직이기 시작한다.
// 켜진 뒤에도 포탑·드론의 평소 경고 시간을 거쳐야 쏘므로 켜지자마자 맞는 일은 없다.
inline const PowerOnSettings PowerOnTuning{
    .firstDelay = .35f,
    .stagger = .2f,
    .rampSeconds = .45f,
    .dormantLight = .15f,
};

class EnemyPowerOn
{
public:
    // 모두 켜진 상태(평소 전투, 바로가기, 재시작).
    void Clear();
    // 문을 넘은 순간 위치 목록(적 자리 순서) 기준으로 가까운 적부터 켜지는 시각을 정한다.
    void Start(std::span<const glm::vec3> positions, const glm::vec3& eye);
    // 모두 꺼진 채로 둔다(다음 방 미리보기).
    void HoldDormant() { dormant = true; }
    void Update(float gameDeltaTime);
    // 이번 갱신까지 새로 켜지기 시작한 적의 위치(켜짐 소리용). 가져가면 비운다.
    std::vector<glm::vec3> TakeStarted() { return std::exchange(started, {}); }
    // 자리 slot의 밝기 배율. 꺼짐 dormantLight → 켜짐 1.
    float Light(std::size_t slot) const;
    bool Awake(std::size_t slot) const { return Progress(slot) >= 1.f; }

private:
    // 켜짐 진행 0~1.
    float Progress(std::size_t slot) const;

    std::vector<float> startTimes;
    std::vector<glm::vec3> positions;
    std::vector<glm::vec3> started;
    float elapsed{};
    bool dormant{};
};
} // namespace aegis::combat
