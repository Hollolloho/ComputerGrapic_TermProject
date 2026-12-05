// 장착 총과 바닥에 떨어진 총을 표시한다. 무기를 획득하거나 파괴하는 판정은 하지 않는다.
#include "weapon_view.h"
#include "cw01c_layout.generated.h"
#include "gameplay/player/player_view.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/trigonometric.hpp>
#include <cmath>

namespace aegis
{
namespace
{
const float WeaponFovY = 60.f;
// front_trim의 부품 오프셋과 OBJ에서 확인한 포구 테두리 중심을 합친 좌표.
const glm::vec3 MuzzleInModel(0.f, .06023339f, .15719947f);
}

bool WeaponView::Init(const std::filesystem::path& root)
{
    std::vector<AtlasPart> parts(weapon_asset::parts.size());
    std::array<AtlasTexture, 5> textures;
    for (std::size_t i = 0; i < parts.size(); ++i)
    {
        parts[i] = {weapon_asset::parts[i].mesh, weapon_asset::parts[i].triangles};
    }
    for (std::size_t i = 0; i < textures.size(); ++i)
    {
        const auto& t = weapon_asset::textures[i];
        textures[i] = {t.name, t.file, t.srgb};
    }
    Reset();
    return atlas.Init(root, root / "asset/cw01c/runtime", parts, textures, weapon_asset::emissionMultiplier) &&
           muzzleEffect.Init(root);
}

void WeaponView::Reset()
{
    recoil = 0;
    tiltZ = 0.f;
    shotCount = 0;
    muzzleEffect.Reset();
}

void WeaponView::OnShot(const glm::vec3& muzzle, const glm::vec3& direction)
{
    recoil = 1;
    ++shotCount;
    muzzleEffect.OnShot(muzzle, direction);
}

void WeaponView::Update(double realDeltaTime, double gameDeltaTime, float strafeAmount)
{
    if (std::isfinite(realDeltaTime) && realDeltaTime >= 0)
    {
        recoil *= std::exp(-14.0f * static_cast<float>(realDeltaTime));
        const float targetTiltZ = strafeAmount * 4.f;
        const float follow = 1.f - std::exp(-12.f * static_cast<float>(realDeltaTime));
        tiltZ += (targetTiltZ - tiltZ) * follow;
    }
    muzzleEffect.Update(static_cast<float>(gameDeltaTime));
}

glm::mat4 WeaponView::ViewmodelTransform() const
{
    const glm::vec3 restPosition(0.16f, -0.16f, -0.50f);
    const glm::vec3 recoilOffset(0, -0.008f * recoil, 0.035f * recoil);
    glm::mat4 mount = glm::translate(glm::mat4(1), restPosition + recoilOffset);
    // 모델의 기본 방향을 180도 돌리고, 손에 든 각도 0.25라디안을 더한다.
    const float rotY = glm::radians(180.f) + 0.25f;
    const float rotX = glm::radians(-4.f + recoil * 5.f);
    mount = glm::rotate(mount, glm::radians(tiltZ), glm::vec3(0, 0, 1));
    mount = glm::rotate(mount, rotY, glm::vec3(0, 1, 0));
    mount = glm::rotate(mount, rotX, glm::vec3(1, 0, 0));
    return mount;
}

glm::vec3 WeaponView::MuzzleWorld(const PlayerView& player) const
{
    glm::vec4 muzzle = ViewmodelTransform() * glm::vec4(MuzzleInModel, 1.f);
    // 두 투영에서 화면 좌표가 같도록 깊이는 유지하고 카메라 X/Y만 보정한다.
    const float scale = std::tan(glm::radians(player.verticalFovDegrees * .5f)) /
                        std::tan(glm::radians(WeaponFovY * .5f));
    muzzle.x *= scale;
    muzzle.y *= scale;
    return glm::vec3(glm::inverse(player.ViewMatrix()) * muzzle);
}

void WeaponView::Draw(float aspect, bool showFlash, float raise) const
{
    if (aspect <= 0)
        return;
    const glm::mat4 projection = glm::perspective(glm::radians(WeaponFovY), aspect, 0.02f, 3.0f);
    // Viewmodel has its own depth pass; it must not inherit distant scene depth.
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    auto mount = ViewmodelTransform();
    // 복도에 들어설 때 총을 화면 아래에서 기존 장착 위치까지 들어 올린다.
    mount[3].y -= .28f * (1.f - raise);
    DrawMeshes(projection, mount, recoil);
    if (showFlash)
    {
        // 포구 바로 앞에 섬광을 그려 총 모델의 깊이에 가리지 않게 한다.
        const auto center = glm::vec3(mount * glm::vec4(MuzzleInModel + glm::vec3(0, 0, .017f), 1));
        muzzleEffect.DrawFlash(projection, center, glm::vec3(mount[2]));
    }
}

void WeaponView::DrawWorldEffects(const glm::mat4& projection, const glm::mat4& view, bool showFlash) const
{
    muzzleEffect.DrawWorld(projection, view, showFlash);
}

void WeaponView::DrawWorld(const glm::mat4& projection, const glm::mat4& view, const glm::vec3& position,
                           float rotYDegrees) const
{
    glm::mat4 model = glm::translate(glm::mat4(1), position);
    model = glm::rotate(model, glm::radians(rotYDegrees), glm::vec3(0, 1, 0));
    DrawMeshes(projection, view * model, 0);
}

void WeaponView::DrawMeshes(const glm::mat4& projection, const glm::mat4& mount, float glow) const
{
    std::array<glm::mat4, weapon_asset::parts.size()> matrices;
    for (std::size_t i = 0; i < matrices.size(); ++i)
    {
        matrices[i] = glm::translate(mount, weapon_asset::parts[i].offset);
    }
    atlas.Draw(projection, glm::mat4(1), matrices, glow);
}

void WeaponView::Clear()
{
    atlas.Clear();
    muzzleEffect.Clear();
    Reset();
}
} // namespace aegis
