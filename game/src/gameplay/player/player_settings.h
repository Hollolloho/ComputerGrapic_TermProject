#pragma once

namespace aegis::player
{
// 월드 거리 단위는 미터, 이동 속도는 초당 미터, 수직 시야각은 도 단위다.
const float MoveSpeed = 3.5f;
const float EyeHeight = 1.50f;
const float BodyHeight = 1.80f;
const float Radius = 0.30f;
const float WorldFovY = 70.f;
// 걸음: 한 걸음 거리(m), 헤드밥으로 눈이 내려가는 최대 높이(m), 걷기 시작·멈출 때 헤드밥이 켜지고 꺼지는 속도(초당)
const float StepLength = 1.10f;
const float HeadBobHeight = 0.035f;
const float HeadBobFadeSpeed = 8.f;
}
