// AudioSystem: 효과음은 처음에 메모리로 풀어 두고 같은 데이터를 여러 목소리가 나눠 쓴다. 배경음은 파일에서 흘려 읽는다.
#include "audio_system.h"
#include <miniaudio/miniaudio.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

namespace aegis::audio
{
namespace
{
constexpr std::size_t SoundCount = static_cast<std::size_t>(SoundId::Count);
constexpr ma_uint32 TestChannels = 2;
constexpr ma_uint32 TestSampleRate = 48000;

// 확인용 기록을 켜는 환경 변수가 있는지 본다.
bool LogRequested()
{
    char* value = nullptr;
    std::size_t size = 0;
    const bool set = _dupenv_s(&value, &size, "AEGIS_AUDIO_LOG") == 0 && value != nullptr;
    std::free(value);
    return set;
}

ma_uint64 Milliseconds(float seconds)
{
    return static_cast<ma_uint64>(std::max(0.f, seconds) * 1000.f);
}
} // namespace

struct AudioSystem::Impl
{
    struct Voice
    {
        std::unique_ptr<ma_sound> sound;
        double startedAt{};
    };

    struct Slot
    {
        std::unique_ptr<ma_sound> prototype; // 파일을 풀어 둔 원본. 직접 재생하지 않는다.
        std::vector<Voice> voices;
        double lastPlay{-1e9};
    };

    struct Loop
    {
        LoopHandle handle{};
        SoundId id{};
        std::unique_ptr<ma_sound> sound;
        bool stopping{};
    };

    struct KeyedLoop
    {
        SoundId id{};
        int key{};
        LoopHandle handle{};
        bool seen{};
    };

    struct Track
    {
        MusicId id{};
        std::unique_ptr<ma_sound> sound;
        bool fadingOut{};
    };

    ma_engine engine{};
    ma_sound_group sfxGroup{}, uiGroup{}, musicGroup{};
    bool engineReady{};
    std::filesystem::path root;
    std::array<Slot, SoundCount> slots;
    std::vector<Loop> loops;
    std::vector<KeyedLoop> keyedLoops; // SyncLoops가 켠 반복음
    std::vector<Track> tracks;
    MusicId requestedMusic{MusicId::None};
    MusicId currentMusic{MusicId::None};
    LoopHandle nextHandle{1};
    double clock{};
    unsigned random{0x2545F491u};
    float bgmVolume{1}, sfxVolume{1};
    bool paused{};
    int missingFiles{};
    std::ofstream log;

    ma_sound_group* Group(SoundBus bus)
    {
        return bus == SoundBus::Ui ? &uiGroup : &sfxGroup;
    }

    // 재생마다 다른 음높이를 주는 결정적인 난수(-1~1).
    float NextJitter()
    {
        random = random * 1664525u + 1013904223u;
        return static_cast<float>(random >> 8) / static_cast<float>(1u << 24) * 2.f - 1.f;
    }

    void Log(const std::string& line)
    {
        if (log.is_open())
            log << clock << ' ' << line << '\n';
    }

    std::string Path(const char* relative) const
    {
        return (root / relative).string();
    }

    void ApplySpatial(ma_sound* sound, const SoundEntry& entry, const glm::vec3* position)
    {
        const bool spatial = entry.spatial && position;
        ma_sound_set_spatialization_enabled(sound, spatial ? MA_TRUE : MA_FALSE);
        if (!spatial)
            return;
        ma_sound_set_position(sound, position->x, position->y, position->z);
        ma_sound_set_min_distance(sound, AudioTuningValues.minDistance);
        ma_sound_set_max_distance(sound, AudioTuningValues.maxDistance);
        ma_sound_set_rolloff(sound, AudioTuningValues.rolloff);
    }

    void ApplyMusicVolume()
    {
        ma_sound_group_set_volume(&musicGroup, bgmVolume * (paused ? AudioTuningValues.pausedMusicVolume : 1.f));
    }

    void StartTrack(MusicId id, float fadeSeconds)
    {
        for (auto& track : tracks)
        {
            if (!track.fadingOut)
            {
                ma_sound_stop_with_fade_in_milliseconds(track.sound.get(), Milliseconds(fadeSeconds));
                track.fadingOut = true;
            }
        }
        currentMusic = MusicId::None;
        const auto& entry = FindMusic(id);
        if (!entry.path)
            return;
        Track track{id, std::make_unique<ma_sound>()};
        const ma_uint32 flags = MA_SOUND_FLAG_STREAM | MA_SOUND_FLAG_NO_SPATIALIZATION;
        if (ma_sound_init_from_file(&engine, Path(entry.path).c_str(), flags, &musicGroup, nullptr,
                                    track.sound.get()) != MA_SUCCESS)
        {
            ++missingFiles;
            Log(std::string("missing music ") + entry.path);
            return;
        }
        ma_sound_set_looping(track.sound.get(), entry.loop ? MA_TRUE : MA_FALSE);
        ma_sound_set_volume(track.sound.get(), entry.volume);
        if (fadeSeconds > 0)
            ma_sound_set_fade_in_milliseconds(track.sound.get(), 0.f, 1.f, Milliseconds(fadeSeconds));
        ma_sound_start(track.sound.get());
        currentMusic = id;
        Log(std::string("music ") + entry.path);
        tracks.push_back(std::move(track));
    }

    void ReleaseLoop(Loop& loop)
    {
        ma_sound_uninit(loop.sound.get());
    }

    void ReleaseAll()
    {
        for (auto& loop : loops)
            ReleaseLoop(loop);
        loops.clear();
        for (auto& track : tracks)
            ma_sound_uninit(track.sound.get());
        tracks.clear();
        for (auto& slot : slots)
        {
            for (auto& voice : slot.voices)
                ma_sound_uninit(voice.sound.get());
            slot.voices.clear();
            if (slot.prototype)
                ma_sound_uninit(slot.prototype.get());
            slot.prototype.reset();
        }
    }
};

AudioSystem::AudioSystem() = default;

AudioSystem::~AudioSystem()
{
    Shutdown();
}

bool AudioSystem::Init(const std::filesystem::path& projectDirectory, bool useDevice)
{
    Shutdown();
    impl = std::make_unique<Impl>();
    impl->root = projectDirectory;
    playCounts.fill(0);
    // 환경 변수 AEGIS_AUDIO_LOG가 있으면 실행 폴더의 audio_log.txt에 재생 기록을 남긴다(확인용).
    if (LogRequested())
        impl->log.open("audio_log.txt", std::ios::trunc);

    ma_engine_config config = ma_engine_config_init();
    if (!useDevice)
    {
        config.noDevice = MA_TRUE;
        config.channels = TestChannels;
        config.sampleRate = TestSampleRate;
    }
    if (ma_engine_init(&config, &impl->engine) != MA_SUCCESS)
    {
        // 소리 장치가 없으면 모든 재생 요청을 조용히 무시한다.
        impl->Log("no audio device: sound disabled");
        impl.reset();
        return false;
    }
    impl->engineReady = true;
    ma_sound_group_init(&impl->engine, 0, nullptr, &impl->sfxGroup);
    ma_sound_group_init(&impl->engine, 0, nullptr, &impl->uiGroup);
    ma_sound_group_init(&impl->engine, 0, nullptr, &impl->musicGroup);
    ma_engine_listener_set_world_up(&impl->engine, 0, 0, 1, 0);

    // 짧은 효과음은 처음에 한 번 풀어 둔다. 재생할 때 파일을 읽지 않는다.
    for (std::size_t i = 0; i < SoundCount; ++i)
    {
        const auto& entry = FindSound(static_cast<SoundId>(i));
        if (!entry.path)
            continue;
        auto prototype = std::make_unique<ma_sound>();
        if (ma_sound_init_from_file(&impl->engine, impl->Path(entry.path).c_str(), MA_SOUND_FLAG_DECODE,
                                    impl->Group(entry.bus), nullptr, prototype.get()) != MA_SUCCESS)
        {
            ++impl->missingFiles;
            impl->Log(std::string("missing sound ") + entry.path);
            continue;
        }
        impl->slots[i].prototype = std::move(prototype);
    }
    impl->Log(std::string("audio ready, sample rate ") + std::to_string(ma_engine_get_sample_rate(&impl->engine)) +
              (useDevice ? "" : " (no device)"));
    return true;
}

void AudioSystem::Shutdown()
{
    if (!impl)
        return;
    impl->ReleaseAll();
    if (impl->engineReady)
    {
        ma_sound_group_uninit(&impl->musicGroup);
        ma_sound_group_uninit(&impl->uiGroup);
        ma_sound_group_uninit(&impl->sfxGroup);
        ma_engine_uninit(&impl->engine);
    }
    impl.reset();
}

bool AudioSystem::Available() const
{
    return impl != nullptr;
}

void AudioSystem::SetVolumes(float sfxVolume, float bgmVolume)
{
    if (!impl)
        return;
    impl->sfxVolume = std::clamp(sfxVolume, 0.f, 1.f);
    impl->bgmVolume = std::clamp(bgmVolume, 0.f, 1.f);
    ma_sound_group_set_volume(&impl->sfxGroup, impl->sfxVolume);
    ma_sound_group_set_volume(&impl->uiGroup, impl->sfxVolume);
    impl->ApplyMusicVolume();
}

void AudioSystem::SetPaused(bool paused)
{
    if (!impl || impl->paused == paused)
        return;
    impl->paused = paused;
    // 묶음을 멈추면 그 안의 소리는 진행하지 않고 기다리다가 다시 이어서 울린다.
    if (paused)
        ma_sound_group_stop(&impl->sfxGroup);
    else
        ma_sound_group_start(&impl->sfxGroup);
    impl->ApplyMusicVolume();
}

void AudioSystem::SetListener(const glm::vec3& eye, const glm::vec3& forward)
{
    if (!impl)
        return;
    ma_engine_listener_set_position(&impl->engine, 0, eye.x, eye.y, eye.z);
    ma_engine_listener_set_direction(&impl->engine, 0, forward.x, forward.y, forward.z);
}

bool AudioSystem::Play(SoundId id)
{
    return Play(id, nullptr);
}

bool AudioSystem::Play(SoundId id, const glm::vec3& position)
{
    return Play(id, &position);
}

bool AudioSystem::Play(const SoundEvent& event)
{
    return Play(event.id, event.spatial ? &event.position : nullptr);
}

bool AudioSystem::Play(SoundId id, const glm::vec3* position)
{
    if (!impl || id >= SoundId::Count)
        return false;
    const auto& entry = FindSound(id);
    auto& slot = impl->slots[static_cast<std::size_t>(id)];
    if (!slot.prototype || entry.loop || entry.maxInstances <= 0)
        return false;
    if (impl->clock - slot.lastPlay < entry.minInterval)
        return false;

    // 쉬고 있는 목소리를 먼저 쓰고, 다 울리는 중이면 새로 만들거나 가장 오래된 것을 다시 쓴다.
    Impl::Voice* voice = nullptr;
    for (auto& candidate : slot.voices)
    {
        if (!ma_sound_is_playing(candidate.sound.get()))
        {
            voice = &candidate;
            break;
        }
    }
    if (!voice && static_cast<int>(slot.voices.size()) < entry.maxInstances)
    {
        Impl::Voice created{std::make_unique<ma_sound>()};
        if (ma_sound_init_copy(&impl->engine, slot.prototype.get(), 0, impl->Group(entry.bus),
                               created.sound.get()) != MA_SUCCESS)
            return false;
        slot.voices.push_back(std::move(created));
        voice = &slot.voices.back();
    }
    if (!voice)
    {
        voice = &*std::min_element(slot.voices.begin(), slot.voices.end(),
                                   [](const Impl::Voice& a, const Impl::Voice& b) { return a.startedAt < b.startedAt; });
    }

    ma_sound* sound = voice->sound.get();
    ma_sound_stop(sound);
    ma_sound_reset_stop_time_and_fade(sound);
    ma_sound_seek_to_pcm_frame(sound, 0);
    ma_sound_set_volume(sound, entry.volume);
    ma_sound_set_pitch(sound, 1.f + entry.pitchJitter * impl->NextJitter());
    impl->ApplySpatial(sound, entry, position);
    ma_sound_start(sound);
    voice->startedAt = impl->clock;
    slot.lastPlay = impl->clock;
    ++playCounts[static_cast<std::size_t>(id)];
    impl->Log(std::string("play ") + entry.path);
    return true;
}

LoopHandle AudioSystem::StartLoop(SoundId id, const glm::vec3& position)
{
    if (!impl || id >= SoundId::Count)
        return NoLoop;
    const auto& entry = FindSound(id);
    auto& slot = impl->slots[static_cast<std::size_t>(id)];
    if (!slot.prototype || !entry.loop)
        return NoLoop;
    const auto playing = std::count_if(impl->loops.begin(), impl->loops.end(),
                                       [&](const Impl::Loop& loop) { return loop.id == id && !loop.stopping; });
    if (playing >= entry.maxInstances)
        return NoLoop;

    Impl::Loop loop{impl->nextHandle++, id, std::make_unique<ma_sound>()};
    if (ma_sound_init_copy(&impl->engine, slot.prototype.get(), 0, impl->Group(entry.bus), loop.sound.get()) !=
        MA_SUCCESS)
        return NoLoop;
    ma_sound_set_looping(loop.sound.get(), MA_TRUE);
    ma_sound_set_volume(loop.sound.get(), entry.volume);
    impl->ApplySpatial(loop.sound.get(), entry, &position);
    ma_sound_set_fade_in_milliseconds(loop.sound.get(), 0.f, 1.f, Milliseconds(AudioTuningValues.loopFadeSeconds));
    ma_sound_start(loop.sound.get());
    ++playCounts[static_cast<std::size_t>(id)];
    impl->Log(std::string("loop start ") + entry.path);
    const LoopHandle handle = loop.handle;
    impl->loops.push_back(std::move(loop));
    return handle;
}

void AudioSystem::MoveLoop(LoopHandle handle, const glm::vec3& position)
{
    if (!impl)
        return;
    for (auto& loop : impl->loops)
    {
        if (loop.handle == handle)
            ma_sound_set_position(loop.sound.get(), position.x, position.y, position.z);
    }
}

void AudioSystem::StopLoop(LoopHandle handle)
{
    if (!impl || handle == NoLoop)
        return;
    for (auto& loop : impl->loops)
    {
        if (loop.handle == handle && !loop.stopping)
        {
            ma_sound_stop_with_fade_in_milliseconds(loop.sound.get(), Milliseconds(AudioTuningValues.loopFadeSeconds));
            loop.stopping = true;
            impl->Log(std::string("loop stop ") + FindSound(loop.id).path);
        }
    }
}

void AudioSystem::SyncLoops(const std::vector<LoopSource>& sources)
{
    if (!impl)
        return;
    for (auto& keyed : impl->keyedLoops)
        keyed.seen = false;
    for (const auto& source : sources)
    {
        auto found = std::find_if(impl->keyedLoops.begin(), impl->keyedLoops.end(), [&](const Impl::KeyedLoop& keyed)
                                  { return keyed.id == source.id && keyed.key == source.key; });
        if (found != impl->keyedLoops.end())
        {
            found->seen = true;
            MoveLoop(found->handle, source.position);
            continue;
        }
        // 동시 재생 수를 넘으면 NoLoop을 받는다. 다음 프레임에 자리가 나면 다시 시도한다.
        const auto handle = StartLoop(source.id, source.position);
        if (handle != NoLoop)
            impl->keyedLoops.push_back({source.id, source.key, handle, true});
    }
    std::erase_if(impl->keyedLoops, [&](const Impl::KeyedLoop& keyed)
    {
        if (keyed.seen)
            return false;
        StopLoop(keyed.handle);
        return true;
    });
}

void AudioSystem::StopEffects()
{
    if (!impl)
        return;
    for (auto& loop : impl->loops)
        impl->ReleaseLoop(loop);
    impl->loops.clear();
    impl->keyedLoops.clear();
    for (auto& slot : impl->slots)
    {
        for (auto& voice : slot.voices)
            ma_sound_stop(voice.sound.get());
    }
    impl->Log("stop effects");
}

bool AudioSystem::ReplaceSound(SoundId id, const char* path)
{
    if (!impl || id >= SoundId::Count || !path)
        return false;
    const auto& entry = FindSound(id);
    auto& slot = impl->slots[static_cast<std::size_t>(id)];
    for (auto& voice : slot.voices)
        ma_sound_uninit(voice.sound.get());
    slot.voices.clear();
    if (slot.prototype)
        ma_sound_uninit(slot.prototype.get());
    slot.prototype.reset();
    auto prototype = std::make_unique<ma_sound>();
    if (ma_sound_init_from_file(&impl->engine, impl->Path(path).c_str(), MA_SOUND_FLAG_DECODE, impl->Group(entry.bus),
                                nullptr, prototype.get()) != MA_SUCCESS)
    {
        impl->Log(std::string("missing sound ") + path);
        return false;
    }
    slot.prototype = std::move(prototype);
    slot.lastPlay = -1e9;
    impl->Log(std::string("replace ") + entry.path + " -> " + path);
    return true;
}

void AudioSystem::PlayMusic(MusicId id)
{
    if (!impl || id == impl->requestedMusic)
        return;
    impl->requestedMusic = id;
    impl->StartTrack(id, AudioTuningValues.musicFadeSeconds);
}

void AudioSystem::Update(float realDeltaTime)
{
    if (!impl)
        return;
    if (std::isfinite(realDeltaTime) && realDeltaTime > 0)
        impl->clock += realDeltaTime;

    // 도입부가 끝나면 겹침 없이 반복부로 이어 간다.
    for (std::size_t i = 0; i < impl->tracks.size(); ++i)
    {
        auto& track = impl->tracks[i];
        const auto next = FindMusic(track.id).next;
        if (!track.fadingOut && next != MusicId::None && ma_sound_at_end(track.sound.get()))
        {
            impl->StartTrack(next, 0.f);
            break;
        }
    }
    // 다 줄어든 배경음과 반복음을 정리한다.
    std::erase_if(impl->tracks, [](Impl::Track& track)
    {
        if (!track.fadingOut || ma_sound_is_playing(track.sound.get()))
            return false;
        ma_sound_uninit(track.sound.get());
        return true;
    });
    std::erase_if(impl->loops, [&](Impl::Loop& loop)
    {
        if (!loop.stopping || ma_sound_is_playing(loop.sound.get()))
            return false;
        impl->ReleaseLoop(loop);
        return true;
    });
}

int AudioSystem::PlayCount(SoundId id) const
{
    return id < SoundId::Count ? playCounts[static_cast<std::size_t>(id)] : 0;
}

int AudioSystem::ActiveVoices(SoundId id) const
{
    if (!impl || id >= SoundId::Count)
        return 0;
    const auto& voices = impl->slots[static_cast<std::size_t>(id)].voices;
    return static_cast<int>(std::count_if(voices.begin(), voices.end(),
                                          [](const Impl::Voice& v) { return ma_sound_is_playing(v.sound.get()); }));
}

int AudioSystem::ActiveLoops() const
{
    if (!impl)
        return 0;
    return static_cast<int>(std::count_if(impl->loops.begin(), impl->loops.end(),
                                          [](const Impl::Loop& loop) { return !loop.stopping; }));
}

int AudioSystem::MissingFiles() const
{
    return impl ? impl->missingFiles : 0;
}

MusicId AudioSystem::CurrentMusic() const
{
    return impl ? impl->currentMusic : MusicId::None;
}
} // namespace aegis::audio
