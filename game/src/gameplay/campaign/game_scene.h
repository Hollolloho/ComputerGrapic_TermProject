#pragma once

#include "audio/audio_system.h"
#include "campaign_environment.h"
#include "campaign_menu.h"
#include "campaign_transition.h"
#include "gameplay/combat/combat_scene.h"
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

struct Camera;
struct GLFWwindow;

namespace aegis
{
// 캠페인 진행과 환경, 메뉴, 전투 장면을 연결한다.
class GameScene
{
public:
    GameScene() = default;
    GameScene(const GameScene&) = delete;
    GameScene& operator=(const GameScene&) = delete;

    bool Init(const std::filesystem::path& projectDirectory);
    void Update(double realDeltaTime, double baseGameDeltaTime, float strafeAmount = 0.f);
    void Draw(int width, int height, const Camera* playerCamera = nullptr) const;

    void SampleInput(GLFWwindow* window, bool canReceiveInput, bool fireClicked);
    void Reset();
    void Clear();
    bool TogglePause();
    void ToggleShotDebug();
    void ToggleCheat();
    // F1~F4 바로가기 전이. 입구 연출 중에는 받지 않는다.
    bool JumpToStage(CampaignStage target);
    bool QuitRequested() const { return quitRequested; }
    bool SettingsActive() const { return flow.Screen() == CampaignScreen::Settings; }
    const GameSettings& Settings() const { return settings; }
    std::string StatusTitle() const;

    bool SetPlayerView(const PlayerView& view);
    void ClearPlayerView();
    bool PlayerControlsActive() const;
    std::uint64_t PlayerSpawnRevision() const { return playerSpawnRevision; }
    bool HasExternalPlayerView() const;
    PlayerView CurrentPlayerView() const;
    std::vector<combat::Collider> PlayerObstacles() const;
    void SetMovementTimeScale(double scale);
    double PreviewTimeScale() const;
    bool AnalysisActive() const;
    bool CloseAnalysis();
    void ScrollAnalysis(double wheelSteps);
    const combat::AnalysisSession& AnalysisState() const;
    const CombatScene& Combat() const;
    const audio::AudioSystem& Audio() const { return audio; }
    // 한 걸음 디딜 때 발소리를 낸다. 걸음 수의 홀짝으로 왼발·오른발 소리를 번갈아 쓴다.
    void PlayFootstep(int stepCount);
    // 디버그: F5 권총음, F6 메뉴 클릭음 후보를 다음 것으로 바꾸고 한 번 들려준다.
    void CycleGunCandidate();
    void CycleClickCandidate();

private:
    // 스테이지 상태에 들어갈 때의 처리. 진행(continuing)은 체력·무기·시점을 이어받고,
    // 바로가기는 그 스테이지를 처음부터(앞 출구는 열린 채로) 시작한다.
    void UpdateWorld(double realDeltaTime, double baseGameDeltaTime, float strafeAmount);
    // 화면·구역에 맞는 배경음, 설정 음량, 일시정지를 맞추고 이번 프레임의 효과음을 재생한다.
    void UpdateAudio(double realDeltaTime);
    audio::MusicId ChooseMusic() const;
    void EnterStage(bool continuing);
    void LoadStage(bool continuing = false);
    void ChooseAction(UiAction action);
    void ApplyAction(UiAction action);
    UiPage Page() const;

    CampaignFlow flow;
    GameSettings settings;
    CampaignEnvironment environment;
    CampaignMenu menu;
    CampaignTransition transition;
    CombatScene combatScene;
    audio::AudioSystem audio;
    int gunCandidate{audio::DefaultGunCandidate};
    int clickCandidate{audio::DefaultClickCandidate};
    float auditionLabelTime{};
    std::wstring AuditionLabel() const;
    std::uint64_t playerSpawnRevision{};

    bool quitRequested{};
    bool inputActive{true};
};
} // namespace aegis
