#include "Camera.h"
#include <algorithm>
#include <cmath>

void Camera::Init()
{
	camUp = glm::vec3(0.f, 1.f, 0.f);
	playerCamera.SetPose(glm::vec3(0.f, 0.f, -1.5f), 0.f, 0.f);
	UpdatePlayerView();
}

void Camera::SetPlayerPose(const glm::vec3& eye, const glm::vec3& forward)
{
	const glm::vec3 root = eye - glm::vec3(0.f, aegis::player::EyeHeight, 0.f);
	const float rotX = glm::degrees(std::asin(std::clamp(forward.y, -1.f, 1.f)));
	const float rotY = glm::degrees(std::atan2(-forward.x, -forward.z));
	playerCamera.SetPose(root, rotY, rotX);
	UpdatePlayerView();
}

void Camera::MovePlayerRoot(const glm::vec3& displacement)
{
	playerCamera.MoveRoot(displacement);
	UpdatePlayerView();
}

void Camera::Rotate(float deltaRotX, float deltaRotY)
{
	playerCamera.Rotate(deltaRotX, deltaRotY);
	UpdatePlayerView();
}

void Camera::UpdatePlayerView()
{
	// 바닥 위치와 Y축 회전을 가진 부모에서 눈 위치와 시선 방향을 구한다.
	camPos = playerCamera.EyePosition();
	camTarget = camPos + playerCamera.ViewDirection();
	UpdateView();
}

void Camera::UpdateView()
{
	view = glm::lookAt(camPos, camTarget, camUp);
}

void Camera::UpdateProjection(int width, int height)
{
	if (width <= 0 || height <= 0)	return;

	const float aspect = static_cast<float>(width) / height;

	projection = glm::perspective(glm::radians(fovy), aspect, 0.1f, 100.f);
}
