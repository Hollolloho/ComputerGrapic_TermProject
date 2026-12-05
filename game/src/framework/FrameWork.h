#pragma once

#include "camera/Camera.h"
#include "gameplay/campaign/game_scene.h"
#include "gameplay/player/player_motion.h"

struct GLFWwindow;

class GameFrameWork
{
public:
	int Run();

private:
	Camera camera;
	aegis::GameScene scene;

	GLFWwindow* window = nullptr;
	bool glfwReady = false;
	bool sceneAttempted = false;
	bool resetRequested = false;
	bool restartFrameTime = true;
	bool wasActive = false;
	bool drawable = false;
	bool fireClicked = false;
	bool cursorCaptured = false;
	bool cameraSynced = false;
	std::uint64_t cameraSpawnRevision = 0;
	double movementTimeScale = 0.05;
	float actualTravel = 0.f;
	// 걸은 거리로 헤드밥과 발소리를 같은 박자에 맞춘다.
	aegis::combat::PlayerStepCycle stepCycle;
	int width = 1920;
	int height = 1080;
	int appliedResolution = -1;
	
	bool Init();
	void Update(double deltaTime);
	void Draw();
	void Clear();
	void ApplyWindowResolution();

	float MovePlayer(const glm::vec3& direction, float step);
	void SyncPlayerCamera(bool inputActive);
	void SendPlayerView();
	void SetCursorCapture(bool captured);
	glm::vec3 ReadMovementDirection() const;
	static void CursorPosCallback(GLFWwindow* window, double x, double y);
	static void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
	static void ScrollCallback(GLFWwindow* window, double xOffset, double yOffset);
	static void WindowFocusCallback(GLFWwindow* window, int focused);
	static void KeyCallBack(GLFWwindow* window, int key, int scancode, int action, int mods);
};
