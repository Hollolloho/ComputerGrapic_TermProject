#pragma once
#include <cstddef>
#include <vector>
#include <glm/glm.hpp>

namespace aegis::combat
{
struct CrystalShard
{
    glm::vec3 position{}, velocity{};
    float age{};
    float lifetime{};
    float size{};
    bool enemy{};
};

void UpdateShards(std::vector<CrystalShard>& shards, float gameDeltaTime);

struct DebrisFragment
{
    glm::vec3 position{}, velocity{};
    glm::vec3 halfSize{};
    glm::mat4 rotation{1};
    glm::mat4 localModel{1}; // 메시를 파편의 회전 중심에 맞춘다.
    float spin{}, scale{1};
    float alpha{1};
    bool grounded{};
};

struct EnemyDebris
{
    float age{};
    bool active{};
    std::vector<DebrisFragment> pieces;
};

// Visual state only. It never owns a gun, collider or damage event.
class DestructionEffects
{
public:
    static constexpr float DebrisLifetime = 6.f, DeathDuration = .8f;
    static constexpr float DebrisFadeDuration = 1.2f;
    void Reset(std::size_t enemyCount = 3);
    // 파괴된 프레임에만 새 파편을 채울 자리를 돌려준다.
    EnemyDebris* ObserveEnemy(std::size_t slot, bool alive);
    void ObserveDrone(std::size_t slot, bool alive, const glm::mat4& world, const glm::vec3& direction);
    void UpdateWorld(float gameDeltaTime);
    void ObserveHealth(int health);
    void UpdateDeath(float realDeltaTime);

    const EnemyDebris& Debris(std::size_t slot) const
    {
        return enemies.at(slot).debris;
    }

    std::size_t EnemyCount() const
    {
        return enemies.size();
    }

    int Bursts() const
    {
        return bursts;
    }

    int DeathEvents() const
    {
        return deaths;
    }

    bool DeathStarted() const
    {
        return deaths != 0;
    }

    bool DeathPlaying() const
    {
        return DeathStarted() && deathAge < DeathDuration;
    }

    float DeathProgress() const
    {
        return deathAge / DeathDuration;
    }

    static glm::mat4 PieceTransform(const DebrisFragment& piece);

private:
    struct EnemyState
    {
        EnemyDebris debris;
        bool known{};
        bool wasAlive{};
    };
    std::vector<EnemyState> enemies = std::vector<EnemyState>(3);
    int bursts{};
    int deaths{};
    float deathAge{};
};
} // namespace aegis::combat
