// 확정된 파괴·사망을 관찰해 효과를 한 번만 시작한다. 피해나 무기는 생성하지 않는다.
#include "destruction_effects.h"
#include "drone/drone_debris.generated.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

namespace aegis::combat
{
void UpdateShards(std::vector<CrystalShard>& shards, float gameDeltaTime)
{
    if (!std::isfinite(gameDeltaTime) || gameDeltaTime <= 0)
        return;

    const glm::vec3 gravity(0, -3.2f, 0);
    for (std::size_t i = 0; i < shards.size();)
    {
        auto& shard = shards[i];
        shard.age += gameDeltaTime;
        if (shard.age >= shard.lifetime)
        {
            shard = shards.back();
            shards.pop_back();
            continue;
        }
        shard.position += shard.velocity * gameDeltaTime + gravity * (0.5f * gameDeltaTime * gameDeltaTime);
        shard.velocity += gravity * gameDeltaTime;
        ++i;
    }
}

void DestructionEffects::Reset(std::size_t enemyCount)
{
    enemies.assign(enemyCount, {});
    bursts = deaths = 0;
    deathAge = 0;
}

EnemyDebris* DestructionEffects::ObserveEnemy(std::size_t slot, bool alive)
{
    if (slot >= enemies.size())
    {
        return nullptr;
    }
    auto& enemy = enemies[slot];
    const bool destroyed = enemy.known && enemy.wasAlive && !alive;
    enemy.known = true;
    enemy.wasAlive = alive;
    if (destroyed)
    {
        enemy.debris = {};
        enemy.debris.active = true;
        ++bursts;
        return &enemy.debris;
    }
    return nullptr;
}

void DestructionEffects::ObserveDrone(std::size_t slot, bool alive, const glm::mat4& world,
                                       const glm::vec3& direction)
{
    auto* debris = ObserveEnemy(slot, alive);
    if (!debris) return;
    debris->pieces.resize(drone_debris_asset::pieceCount);
    const float scale = glm::length(glm::vec3(world[0]));
    const glm::mat4 rotation(glm::vec4(glm::vec3(world[0]) / scale, 0),
                             glm::vec4(glm::vec3(world[1]) / scale, 0),
                             glm::vec4(glm::vec3(world[2]) / scale, 0), glm::vec4(0, 0, 0, 1));
    for (std::size_t i = 0; i < debris->pieces.size(); ++i)
    {
        const float angle = static_cast<float>(i) * 2.39996323f;
        auto& piece = debris->pieces[i];
        piece.position = glm::vec3(world * glm::vec4(drone_debris_asset::pieces[i].origin, 1));
        piece.halfSize = drone_debris_asset::pieces[i].halfSize;
        // 실제 피격 방향에 흩어지는 힘을 더한다. 코어 정지 명령은 방향 없이 흩어진다.
        piece.velocity = direction * 2.8f + glm::vec3(std::cos(angle) * 1.6f,
            1.1f + .2f * static_cast<float>(i % 3), std::sin(angle) * 1.6f);
        piece.rotation = rotation;
        piece.spin = 2.5f + .35f * static_cast<float>(i);
        piece.scale = scale;
    }
}

void DestructionEffects::UpdateWorld(float gameDeltaTime)
{
    if (!std::isfinite(gameDeltaTime) || gameDeltaTime <= 0) return;
    for (auto& enemy : enemies)
    {
        auto& item = enemy.debris;
        if (!item.active) continue;
        const float dt = std::min(gameDeltaTime, DebrisLifetime - item.age);
        // 회전한 충돌 상자로 바닥 Y=0 접촉을 근사한다.
        const int steps = std::max(1, static_cast<int>(std::ceil(dt * 120.f)));
        const float step = dt / steps;
        for (int j = 0; j < steps; ++j)
        {
            for (std::size_t i = 0; i < item.pieces.size(); ++i)
            {
                auto& piece = item.pieces[i];
                if (piece.alpha <= 0.f) continue;
                // 첫 착지 뒤에는 다시 튀어도 페이드를 이어 간다.
                if (piece.grounded)
                    piece.alpha = std::max(0.f, piece.alpha - step / DebrisFadeDuration);
                const glm::vec3 axis = glm::normalize(glm::vec3(1, .4f + static_cast<float>(i % 8), .7f));
                piece.rotation = glm::rotate(piece.rotation, piece.spin * step, axis);
                const auto half = piece.halfSize * piece.scale;
                const float height = std::abs(piece.rotation[0].y) * half.x +
                    std::abs(piece.rotation[1].y) * half.y + std::abs(piece.rotation[2].y) * half.z;
                piece.position += piece.velocity * step + glm::vec3(0, -4.9f * step * step, 0);
                piece.velocity.y -= 9.8f * step;
                if (piece.position.y <= height)
                {
                    piece.grounded = true;
                    piece.position.y = height;
                    piece.velocity.y = piece.velocity.y < -1.f ? -piece.velocity.y * .18f : 0.f;
                    piece.velocity.x *= std::exp(-6.f * step);
                    piece.velocity.z *= std::exp(-6.f * step);
                    piece.spin *= std::exp(-8.f * step);
                }
            }
        }
        item.age += dt;
        item.active = false;
        if (item.age < DebrisLifetime)
        {
            for (const DebrisFragment& piece : item.pieces)
            {
                if (piece.alpha > 0.f)
                {
                    item.active = true;
                    break;
                }
            }
        }
    }
}

glm::mat4 DestructionEffects::PieceTransform(const DebrisFragment& fragment)
{
    return glm::scale(glm::translate(glm::mat4(1), fragment.position) * fragment.rotation,
                      glm::vec3(fragment.scale)) * fragment.localModel;
}

void DestructionEffects::ObserveHealth(int health)
{
    if (health <= 0 && !DeathStarted())
    {
        deaths = 1;
        deathAge = 0;
    }
}

void DestructionEffects::UpdateDeath(float realDeltaTime)
{
    if (DeathPlaying() && std::isfinite(realDeltaTime) && realDeltaTime > 0)
    {
        deathAge = std::min(DeathDuration, deathAge + realDeltaTime);
    }
}

} // namespace aegis::combat
