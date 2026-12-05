#include "FrameWork.h"
#include "gameplay/player/player_motion.h"
#include "gameplay/player/player_settings.h"
#include "gameplay/player/player_view.h"
#include "gameplay/campaign/campaign_stage_fsm.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>

namespace
{
	const double MaxSimulationStep = 0.05;
	bool moveForward = false;
	bool moveBackward = false;
	bool moveLeft = false;
	bool moveRight = false;
	bool mouseFocused = false;
	bool firstMouse = true;
	double lastMouseX = 0.0;
	double lastMouseY = 0.0;
	double mouseDeltaX = 0.0;
	double mouseDeltaY = 0.0;
}

int GameFrameWork::Run()
{
	if (!Init())
	{
		Clear();
		return 1;
	}

	double previousTime = glfwGetTime();
	while (!glfwWindowShouldClose(window))
	{
		glfwPollEvents();
		if (glfwWindowShouldClose(window))
			break;

		double currentTime = glfwGetTime();
		double deltaTime = currentTime - previousTime;
		// 창 끌기·멈춤 뒤 수 초가 한꺼번에 흐르지 않게 한 프레임은 0.25초까지만 처리한다.
		const double MaxFrameTime = 0.25;
		deltaTime = std::min(deltaTime, MaxFrameTime);
		previousTime = currentTime;
		Update(deltaTime);
		if (glfwWindowShouldClose(window))
			break;
		Draw();
	}
	Clear();
	return 0;
}

bool GameFrameWork::Init()
{
	if (!glfwInit())
		return false;
	glfwReady = true;
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	const auto initialSize = aegis::GameSettingsConfig::Resolutions[aegis::GameSettingsConfig::DefaultResolution];
	window = glfwCreateWindow(initialSize.width, initialSize.height, "AEGIS", nullptr, nullptr);
	if (!window)
		return false;
	glfwMakeContextCurrent(window);
	glewExperimental = GL_TRUE;
	if (glewInit() != GLEW_OK)
		return false;
	glfwSwapInterval(1);
	glEnable(GL_DEPTH_TEST);
	glClearColor(0.08f, 0.11f, 0.15f, 1.0f);

	camera.Init();
	sceneAttempted = true;
	if (!scene.Init("."))
		return false;
	ApplyWindowResolution();
	glfwSetWindowUserPointer(window, this);
	glfwSetKeyCallback(window, KeyCallBack);
	glfwSetMouseButtonCallback(window, MouseButtonCallback);
	glfwSetCursorPosCallback(window, CursorPosCallback);
	glfwSetScrollCallback(window, ScrollCallback);
	glfwSetWindowFocusCallback(window, WindowFocusCallback);
	glfwSetWindowIconifyCallback(window, WindowFocusCallback);
	WindowFocusCallback(window, glfwGetWindowAttrib(window, GLFW_FOCUSED));

	std::cout << "WASD: move | mouse: aim | LMB: fire | E: use | G: drop | Shift: normal time\n"
		"E at unlocked door: open | R: restart campaign | Esc/Space: pause | Q: quit\n";
	return true;
}

void GameFrameWork::Update(double deltaTime)
{
	ApplyWindowResolution();
	glfwGetFramebufferSize(window, &width, &height);
	drawable = width > 0 && height > 0 && !glfwGetWindowAttrib(window, GLFW_ICONIFIED);
	const bool active = drawable && mouseFocused;
	if (resetRequested)
	{
		scene.Reset();
		resetRequested = false;
	}

	const bool inputActive = active && wasActive && !restartFrameTime;
	actualTravel = 0.f;
	movementTimeScale = 0.05;
	SyncPlayerCamera(inputActive);
	glm::vec3 direction(0.f);
	const bool strafing = moveLeft != moveRight;
	if (cursorCaptured)
	{
		// 마우스와 WASD는 렌더 프레임마다 한 번만 읽는다.
		camera.Rotate(-static_cast<float>(mouseDeltaY) * scene.Settings().MouseSensitivity(),
			-static_cast<float>(mouseDeltaX) * scene.Settings().MouseSensitivity());
		SendPlayerView();
		direction = ReadMovementDirection();
	}
	mouseDeltaX = mouseDeltaY = 0.0;
	scene.SampleInput(window, inputActive, fireClicked);
	fireClicked = false;
	SyncPlayerCamera(inputActive);

	if (scene.QuitRequested())
	{
		glfwSetWindowShouldClose(window, GLFW_TRUE);
		return;
	}
	// 긴 프레임도 남은 시간까지 처리한다. 각 구간의 실제 이동량으로 전투 배속을 정한다.
	double remaining = deltaTime;
	while (inputActive && remaining > 0.0)
	{
		const double step = std::min(remaining, MaxSimulationStep);
		float strafeAmount = 0.f;
		if (scene.PlayerControlsActive())
			strafeAmount = MovePlayer(direction, static_cast<float>(step));
		scene.Update(step, step * scene.PreviewTimeScale(), strafing ? strafeAmount : 0.f);
		remaining -= step;
	}
	// 이번 프레임에 실제로 걸은 거리(속도 × deltaTime, 벽에 막히면 0)로 걸음 위상을 진행한다.
	// 헤드밥이 가장 낮은 점을 지나는 순간에만 발소리를 한 번 낸다.
	if (stepCycle.Advance(actualTravel, static_cast<float>(deltaTime)))
		scene.PlayFootstep(stepCycle.StepCount());

	SyncPlayerCamera(inputActive);
	wasActive = active;
	restartFrameTime = false;
}

void GameFrameWork::ApplyWindowResolution()
{
	const int resolution = scene.Settings().ResolutionIndex();
	if (resolution == appliedResolution)
		return;
	const auto size = aegis::GameSettingsConfig::Resolutions[resolution];
	int windowWidth = 0;
	int windowHeight = 0;
	glfwGetWindowSize(window, &windowWidth, &windowHeight);
	if (windowWidth != size.width || windowHeight != size.height)
	{
		if (glfwGetWindowAttrib(window, GLFW_MAXIMIZED))
			glfwRestoreWindow(window);
		glfwSetWindowSize(window, size.width, size.height);
	}
	appliedResolution = resolution;
}

float GameFrameWork::MovePlayer(const glm::vec3& direction, float step)
{
	const glm::vec3 desired = direction * (aegis::player::MoveSpeed * step);
	const auto walls = scene.PlayerObstacles();
	const auto movement = aegis::combat::MovePlayer(camera.camPos, desired, walls);
	camera.MovePlayerRoot(movement.displacement);
	actualTravel += glm::length(glm::vec2(movement.displacement.x, movement.displacement.z));
	movementTimeScale = aegis::combat::MovementTimeScale(movement.displacement, step, aegis::player::MoveSpeed);
	scene.SetMovementTimeScale(movementTimeScale);
	SendPlayerView();

	// 충돌 후 실제 이동량을 카메라 좌표로 바꾸면 X가 좌우 이동 거리다.
	const glm::vec4 cameraMovement = camera.view * glm::vec4(movement.displacement, 0.f);
	return std::clamp(cameraMovement.x / (aegis::player::MoveSpeed * step), -1.f, 1.f);
}

glm::vec3 GameFrameWork::ReadMovementDirection() const
{
	float forwardInput = 0.f;
	float rightInput = 0.f;
	if (moveForward) forwardInput += 1.f;
	if (moveBackward) forwardInput -= 1.f;
	if (moveLeft) rightInput -= 1.f;
	if (moveRight) rightInput += 1.f;
	return aegis::combat::RequestedPlayerMovement(camera.camTarget - camera.camPos,
		forwardInput, rightInput, 1.f);
}

void GameFrameWork::SendPlayerView()
{
	scene.SetPlayerView({ camera.camPos, camera.camTarget - camera.camPos, camera.camUp, camera.fovy });
}

void GameFrameWork::SyncPlayerCamera(bool inputActive)
{
	const bool playing = scene.PlayerControlsActive();
	if (playing && (!cameraSynced || cameraSpawnRevision != scene.PlayerSpawnRevision() ||
		!scene.HasExternalPlayerView()))
	{
		const aegis::PlayerView view = scene.CurrentPlayerView();
		camera.camUp = view.up;
		camera.SetPlayerPose(view.eye, view.forward);
		movementTimeScale = 0.05;
		actualTravel = 0.f;
		stepCycle.Reset();
		cameraSpawnRevision = scene.PlayerSpawnRevision();
		cameraSynced = true;
		firstMouse = true;
		mouseDeltaX = mouseDeltaY = 0.0;
	}
	SetCursorCapture(playing && inputActive);
	if (playing && inputActive)
	{
		SendPlayerView();
		scene.SetMovementTimeScale(movementTimeScale);
	}
}

void GameFrameWork::Draw()
{
	if (!drawable)
	{
		glfwWaitEventsTimeout(0.1);
		return;
	}
	glViewport(0, 0, width, height);
	camera.UpdateProjection(width, height);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	const Camera* playerCamera = nullptr;
	if (cameraSynced && scene.HasExternalPlayerView() && !scene.AnalysisActive())
	{
		playerCamera = &camera;
		// 헤드밥: 화면을 그릴 때만 눈 높이를 내린다. 이동·충돌·조준은 흔들리지 않은 camPos를 쓴다.
		const glm::vec3 bob(0.f, stepCycle.BobOffset(), 0.f);
		camera.view = glm::lookAt(camera.camPos + bob, camera.camTarget + bob, camera.camUp);
	}
	scene.Draw(width, height, playerCamera);
	glfwSwapBuffers(window);
}

void GameFrameWork::Clear()
{
	// 부분 초기화 실패도 GL 컨텍스트가 살아 있을 때 해제한다.
	if (sceneAttempted)
	{
		scene.Clear();
		sceneAttempted = false;
	}
	if (window)
	{
		glfwDestroyWindow(window);
		window = nullptr;
	}
	if (glfwReady)
	{
		glfwTerminate();
		glfwReady = false;
	}
}

void GameFrameWork::SetCursorCapture(bool captured)
{
	if (cursorCaptured == captured)
		return;
	cursorCaptured = captured;
	firstMouse = true;
	mouseDeltaX = mouseDeltaY = 0.0;
	glfwSetInputMode(window, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
}

void GameFrameWork::CursorPosCallback(GLFWwindow* window, double x, double y)
{
	const auto& game = *static_cast<GameFrameWork*>(glfwGetWindowUserPointer(window));
	if (!mouseFocused || !game.cursorCaptured)
		return;
	if (!firstMouse)
	{
		mouseDeltaX += x - lastMouseX;
		mouseDeltaY += y - lastMouseY;
	}
	lastMouseX = x;
	lastMouseY = y;
	firstMouse = false;
}

void GameFrameWork::MouseButtonCallback(GLFWwindow* window, int button, int action, int)
{
	auto& game = *static_cast<GameFrameWork*>(glfwGetWindowUserPointer(window));
	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS && game.cursorCaptured)
		game.fireClicked = true;
}

void GameFrameWork::ScrollCallback(GLFWwindow* window, double, double yOffset)
{
	auto& game = *static_cast<GameFrameWork*>(glfwGetWindowUserPointer(window));
	if (mouseFocused)
		game.scene.ScrollAnalysis(yOffset);
}

void GameFrameWork::WindowFocusCallback(GLFWwindow* window, int)
{
	auto& game = *static_cast<GameFrameWork*>(glfwGetWindowUserPointer(window));
	mouseFocused = glfwGetWindowAttrib(window, GLFW_FOCUSED) && !glfwGetWindowAttrib(window, GLFW_ICONIFIED);
	game.restartFrameTime = true;
	firstMouse = true;
	mouseDeltaX = mouseDeltaY = 0.0;
	if (!mouseFocused)
	{
		moveForward = moveBackward = moveLeft = moveRight = false;
		game.SetCursorCapture(false);
	}
}

void GameFrameWork::KeyCallBack(GLFWwindow* window, int key, int, int action, int)
{
	if (action != GLFW_PRESS && action != GLFW_RELEASE)
		return;
	auto& game = *static_cast<GameFrameWork*>(glfwGetWindowUserPointer(window));
	if (key == GLFW_KEY_Q && action == GLFW_RELEASE)
		glfwSetWindowShouldClose(window, GLFW_TRUE);
	else if (key == GLFW_KEY_W) moveForward = (action == GLFW_PRESS);
	else if (key == GLFW_KEY_S) moveBackward = (action == GLFW_PRESS);
	else if (key == GLFW_KEY_A) moveLeft = (action == GLFW_PRESS);
	else if (key == GLFW_KEY_D) moveRight = (action == GLFW_PRESS);
	if (action != GLFW_PRESS)
		return;
	if (key == GLFW_KEY_ESCAPE)
	{
		if (!game.scene.CloseAnalysis())
		{
			game.scene.TogglePause();
		}
		game.restartFrameTime = true;
	}
	else if (key == GLFW_KEY_SPACE && !game.scene.AnalysisActive() && !game.scene.SettingsActive())
	{
		game.scene.TogglePause();
		game.restartFrameTime = true;
	}
	else if (key == GLFW_KEY_F5)
	{
		// 디버그: 권총음 후보를 다음 것으로 바꾸고 한 번 들려준다.
		game.scene.CycleGunCandidate();
	}
	else if (key == GLFW_KEY_F9)
	{
		// 치트: 무적과 무한 탄약을 켜고 끈다.
		game.scene.ToggleCheat();
	}
	else if (key == GLFW_KEY_R)
	{
		game.resetRequested = true;
		game.restartFrameTime = true;
	}
	else
	{
		// F1~F4: 스테이지 FSM 바로가기 전이. 키와 스테이지 연결은 StageShortcuts 표에 있다.
		aegis::CampaignStage stage;
		if (aegis::FindStageShortcut(key, stage) && game.scene.JumpToStage(stage))
			game.restartFrameTime = true;
	}
}
