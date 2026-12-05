#include "game_settings.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <string>

namespace aegis
{
namespace
{
constexpr std::array<const char*, static_cast<std::size_t>(GameSetting::Count)> SettingKeys{
    "mouse_sensitivity", "master_volume", "bgm_volume", "sfx_volume", "window_resolution"};

std::string Trim(const std::string& text)
{
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}
} // namespace

void GameSettings::ResetDefaults()
{
    for (std::size_t i = 0; i < values.size(); ++i)
        values[i] = GameSettingsConfig::Range(static_cast<GameSetting>(i)).defaultValue;
}

float GameSettings::Value(GameSetting setting) const
{
    const auto index = static_cast<std::size_t>(setting);
    return index < values.size() ? values[index] : 0.f;
}

bool GameSettings::Set(GameSetting setting, float value)
{
    const auto index = static_cast<std::size_t>(setting);
    if (index >= values.size() || !std::isfinite(value)) return false;
    const auto range = GameSettingsConfig::Range(setting);
    value = std::clamp(value, range.minimum, range.maximum);
    value = range.minimum + std::round((value - range.minimum) / range.step) * range.step;
    value = std::clamp(value, range.minimum, range.maximum);
    // 부동소수점 오차만 있는 같은 값은 저장과 화면 갱신을 반복하지 않는다.
    if (std::abs(values[index] - value) < range.step * .5f) return false;
    values[index] = value;
    return true;
}

bool GameSettings::Load(const std::filesystem::path& path)
{
    ResetDefaults();
    std::ifstream file(path);
    if (!file) return false;
    GameSettings loaded;
    std::string line;
    while (std::getline(file, line))
    {
        // 메모장에서 저장한 UTF-8 BOM과 INI 주석, 구역 이름을 허용한다.
        if (line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);
        line = Trim(line.substr(0, line.find_first_of(";#")));
        if (line.empty() || (line.front() == '[' && line.back() == ']')) continue;
        const auto equals = line.find('=');
        if (equals == std::string::npos) return false;
        const auto key = Trim(line.substr(0, equals));
        for (std::size_t i = 0; i < SettingKeys.size(); ++i)
        {
            if (key != SettingKeys[i]) continue;
            std::istringstream input(Trim(line.substr(equals + 1)));
            input.imbue(std::locale::classic());
            float value{};
            if (!(input >> value) || !std::isfinite(value)) return false;
            input >> std::ws;
            if (!input.eof()) return false;
            loaded.Set(static_cast<GameSetting>(i), value);
        }
    }
    if (file.bad()) return false;
    // 전체 파싱이 끝난 경우에만 적용한다. 손상된 파일은 기본값을 유지한다.
    values = loaded.values;
    return true;
}

bool GameSettings::Save(const std::filesystem::path& path)
{
    std::ofstream file(path);
    file.imbue(std::locale::classic());
    file << std::setprecision(std::numeric_limits<float>::max_digits10);
    for (std::size_t i = 0; i < values.size(); ++i)
        file << SettingKeys[i] << '=' << values[i] << '\n';
    file.close();
    saveSucceeded = !file.fail();
    return saveSucceeded;
}
} // namespace aegis
