#pragma once
#include "gameplay/combat/combat.h"

namespace aegis::combat
{
struct PlayerMove
{
    glm::vec3 eye{}, displacement{};
    bool blocked{};
};

// 시선의 수평 방향과 입력 축으로 이동량을 구한다. 대각선도 같은 거리를 이동한다.
glm::vec3 RequestedPlayerMovement(const glm::vec3& viewDirection, float forwardInput, float rightInput,
                                 float distance);

// Grounded 0.6m-wide, 1.8m-high player; small floor trim is not a wall.
PlayerMove MovePlayer(const glm::vec3& eye, const glm::vec3& desired, const std::vector<Collider>& walls);
double MovementTimeScale(const glm::vec3& actualDisplacement, double realDeltaTime, double normalSpeed);

// 실제로 걸은 거리로 걸음 위상을 진행한다. 헤드밥 높이와 발소리가 같은 위상을 쓰므로
// 카메라가 가장 낮아지는 순간마다 발소리가 정확히 한 번 난다. 벽에 막혀 못 걸으면 위상도 멈춘다.
class PlayerStepCycle
{
public:
    // 이번 프레임에 걸은 수평 거리(m)와 프레임 시간(초). 가장 낮은 점(발 딛는 순간)을 지나면 true.
    bool Advance(float travel, float deltaTime);
    // 눈 높이에 더할 값(0 이하). 화면에만 쓰고 이동·충돌·조준에는 쓰지 않는다.
    float BobOffset() const;
    // 지금까지 디딘 걸음 수. 홀짝으로 왼발·오른발 소리를 고른다.
    int StepCount() const { return stepCount; }
    void Reset();

private:
    float phase = 0.f;  // 한 걸음 안의 위치(0~1). 0.5가 가장 낮은 점이다.
    float weight = 0.f; // 걷는 중 1, 멈추면 0으로 줄어 헤드밥이 부드럽게 사라진다.
    int stepCount = 0;
};
} // namespace aegis::combat
