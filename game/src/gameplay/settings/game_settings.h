#pragma once

#include <array>
#include <filesystem>
#include <iterator>

namespace aegis
{
enum class GameSetting { MouseSensitivity, MasterVolume, BgmVolume, SfxVolume, Resolution, Count };

struct WindowSize
{
    int width, height;
};

struct SettingRange
{
    float defaultValue, minimum, maximum, step;
    float keyStep; // ←→ 키 한 번에 바뀌는 양
};

// 감도는 마우스 이동 한 단위당 회전 각도, 볼륨은 백분율이다.
struct GameSettingsConfig
{
    static constexpr SettingRange MouseSensitivity{0.167f, 0.05f, 0.5f, 0.001f, 0.01f};
    static constexpr SettingRange Volume{100.f, 0.f, 100.f, 5.f, 5.f};
    static constexpr WindowSize Resolutions[] = {{960, 540}, {1280, 720}, {1600, 900}, {1920, 1080}};
    static constexpr int DefaultResolution = 3;
    static constexpr SettingRange Resolution{static_cast<float>(DefaultResolution), 0.f,
                                             static_cast<float>(std::size(Resolutions) - 1), 1.f, 1.f};
    static constexpr const char* FileName = "settings.ini";
    static constexpr int SensitivityDecimals = 3;

    static constexpr SettingRange Range(GameSetting setting)
    {
        if (setting == GameSetting::Resolution)
            return Resolution;
        if (setting == GameSetting::MouseSensitivity)
            return MouseSensitivity;
        return Volume;
    }
};

class GameSettings
{
public:
    GameSettings() { ResetDefaults(); }
    void ResetDefaults();
    bool Load(const std::filesystem::path& path = GameSettingsConfig::FileName);
    bool Save(const std::filesystem::path& path = GameSettingsConfig::FileName);
    bool LastSaveSucceeded() const { return saveSucceeded; }
    float Value(GameSetting setting) const;
    bool Set(GameSetting setting, float value);

    float MouseSensitivity() const { return Value(GameSetting::MouseSensitivity); }
    float MasterVolume() const { return Value(GameSetting::MasterVolume) / GameSettingsConfig::Volume.maximum; }
    float BgmVolume() const { return Value(GameSetting::BgmVolume) / GameSettingsConfig::Volume.maximum; }
    float SfxVolume() const { return Value(GameSetting::SfxVolume) / GameSettingsConfig::Volume.maximum; }
    int ResolutionIndex() const { return static_cast<int>(Value(GameSetting::Resolution)); }
    // 소리 재생은 하지 않는다. 향후 오디오 코드가 읽는 최종 배율(0~1)이다.
    float EffectiveBgmVolume() const { return MasterVolume() * BgmVolume(); }
    float EffectiveSfxVolume() const { return MasterVolume() * SfxVolume(); }

private:
    std::array<float, static_cast<std::size_t>(GameSetting::Count)> values{};
    bool saveSucceeded{true};
};
} // namespace aegis
