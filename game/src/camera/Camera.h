#pragma once

#include "main/Common.h"
#include "gameplay/player/player_camera.h"
#include "gameplay/player/player_settings.h"

struct Camera
{
    glm::vec3 camPos{ 0.0f };
    glm::vec3 camTarget{ 0.0f };
    glm::vec3 camUp{ 0.0f, 1.0f, 0.0f };

    float fovy = aegis::player::WorldFovY;
    glm::mat4 view{ 1.0f };
    glm::mat4 projection{ 1.0f };

    void Init();
    void SetPlayerPose(const glm::vec3& eye, const glm::vec3& forward);
    void MovePlayerRoot(const glm::vec3& displacement);
    void Rotate(float deltaRotX, float deltaRotY);
    void UpdateView();
    void UpdateProjection(int width, int height);

private:
    void UpdatePlayerView();
    aegis::PlayerCamera playerCamera;
};

