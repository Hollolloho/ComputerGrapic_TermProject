#pragma once

#include "main/Common.h"
#include "loader/RenderMesh.h"
#include <array>

class CombatMap
{
public:
	bool Init();
	bool Init(const std::filesystem::path& runtimeRoot);
	void Draw(const glm::mat4& scene, const glm::vec3& eye, bool entryOnly = false, GLuint entranceTexture = 0) const;
	void Clear();

private:
	void DrawVisibleMesh(std::size_t meshIndex, const std::array<glm::vec4, 6>& planes) const;

	// 메시별 월드 경계 상자. 화면 밖 메시를 그리지 않을 때 쓴다(meshes와 같은 순서).
	struct MeshBounds
	{
		glm::vec3 low, high;
	};

	std::vector<RenderMesh> meshes;
	std::vector<MeshBounds> meshBounds;
	std::vector<std::size_t> entryMeshes;
	GLuint shaderProgram = 0;
	GLint transformLocation = -1;
	GLint colorLocation = -1;
	GLint emissionLocation = -1;
	GLint eyeLocation = -1;
	GLint facadeTextureLocation = -1;
	GLint hasFacadeTextureLocation = -1;
	GLint doorLightPosLocation = -1;
	GLint specularLocation = -1;
	GLint shininessLocation = -1;
};
