#pragma once

#include "gameplay/combat/combat.h"
#include <vector>

namespace aegis::combat
{

struct DroppedWeapon
{
    ObjectId id;
    glm::vec3 position;
    int rounds;
};
enum class WeaponInteraction
{
    None,
    Pickup
};

// One equipped instance. IDs travel with bullets and intact dropped weapons.
class WeaponInventory
{
public:
    void Reset();
    int Rounds() const { return rounds; }
    bool NeedsAmmo() const { return Armed() && rounds < MagazineSize; }
    int Capacity() const { return MagazineSize; }
    void SpendRound() { --rounds; }
    void SpawnAmmo(const glm::vec3& position);
    void CollectAmmo(const glm::vec3& eye, const std::vector<Collider>& obstacles);
    const std::vector<glm::vec3>& AmmoDrops() const { return ammoDrops; }

    bool Armed() const
    {
        return equipped != 0;
    }

    ObjectId EquippedId() const
    {
        return equipped;
    }

    bool Break(ObjectId sourceId);
    bool Drop(const glm::vec3& eye, const glm::vec3& direction, const std::vector<Collider>& obstacles);
    bool SpawnDrop(const glm::vec3& position);
    // 조준선 안에 상호작용할 무기가 없으면 -1을 돌려준다.
    float InteractionDistance(const glm::vec3& eye, const glm::vec3& direction,
                              const std::vector<Collider>& obstacles) const;
    WeaponInteraction Hint(const glm::vec3& eye, const glm::vec3& direction,
                           const std::vector<Collider>& obstacles) const;
    bool Interact(const glm::vec3& eye, const glm::vec3& direction, const std::vector<Collider>& obstacles);

    const std::vector<DroppedWeapon>& Drops() const
    {
        return drops;
    }

    int Breaks() const
    {
        return breaks;
    }


    int Pickups() const
    {
        return pickups;
    }


    Collider HeldCollider(const glm::vec3& eye, const glm::vec3& direction) const;

private:
    bool FindInteraction(const glm::vec3& eye, const glm::vec3& direction,
                         const std::vector<Collider>& obstacles, Hit& hit) const;
    static const int MagazineSize = 4;
    int rounds{MagazineSize};
    std::vector<glm::vec3> ammoDrops;
    ObjectId equipped{1}, nextId{2};
    std::vector<DroppedWeapon> drops;
    int breaks{};
    int pickups{};
};

} // namespace aegis::combat
