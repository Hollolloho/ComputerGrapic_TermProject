// 캠페인 화면·구역과 전투 장면의 소리 요청을 AudioSystem에 전달한다.
#include "game_scene.h"

namespace aegis
{
audio::MusicId GameScene::ChooseMusic() const
{
    switch (flow.Screen())
    {
    case CampaignScreen::Title:
    case CampaignScreen::Help:
    case CampaignScreen::Victory:
        return audio::MusicId::Title;
    case CampaignScreen::Paused:
    case CampaignScreen::Settings:
        // 일시정지·설정 화면은 열기 전의 곡을 줄여서 계속 튼다.
        return audio::MusicId::None;
    default:
        return audio::StageMusic[static_cast<int>(flow.Stage())];
    }
}

void GameScene::UpdateAudio(double realDeltaTime)
{
    // 설정 화면의 슬라이더 값이 바로 들리도록 매 프레임 최종 음량을 넣는다.
    audio.SetVolumes(settings.EffectiveSfxVolume(), settings.EffectiveBgmVolume());
    const bool worldPaused = !flow.WorldRuns() || transition.Active() || AnalysisActive();
    audio.SetPaused(worldPaused);
    if (const auto music = ChooseMusic(); music != audio::MusicId::None)
        audio.PlayMusic(music);

    for (const auto id : menu.TakeSounds())
        audio.Play(id);

    const auto view = combatScene.CurrentPlayerView();
    audio.SetListener(view.eye, view.forward);
    // 전투가 멈춘 동안 생긴 요청은 없지만, 남은 것이 있어도 화면이 바뀐 뒤 늦게 울리지 않게 비운다.
    for (const auto& event : combatScene.TakeSounds())
    {
        if (!worldPaused)
            audio.Play(event);
    }
    // 타이틀·도움말에서는 전투 반복음을 모두 끈다. 일시정지 중에는 묶음째 멈춰 있다.
    const bool combatVisible = flow.Screen() != CampaignScreen::Title && flow.Screen() != CampaignScreen::Help &&
                               flow.Stage() != CampaignStage::Entry;
    audio.SyncLoops(combatVisible ? combatScene.LoopSources() : std::vector<audio::LoopSource>{});
    audio.Update(static_cast<float>(realDeltaTime));
}
} // namespace aegis
