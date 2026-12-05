#include "CombatMap.h"
#include "interlock_layout.h"
#include "loader/Shader.h"
#include "loader/model_loader.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>

namespace
{
	// 벽의 각 수직 면을 바닥에 투영한 선분. 가장 가까운 면의 법선이 방 안을 향한다.
	struct WallFace
	{
		glm::vec2 start, end;
		glm::vec3 normal;
	};

	std::vector<WallFace> FindWallFaces(const aegis::ModelData& model)
	{
		std::vector<WallFace> walls;
		for (const auto& mesh : model.meshes)
		{
			if (mesh.name.find("wall_solid") == std::string::npos)
				continue;

			for (size_t i = 0; i < mesh.indices.size(); i += 3)
			{
				const auto& a = mesh.vertices[mesh.indices[i]];
				if (std::abs(a.normal.y) > 0.01f)
					continue;
				const auto& b = mesh.vertices[mesh.indices[i + 1]].position;
				const auto& c = mesh.vertices[mesh.indices[i + 2]].position;
				const glm::vec2 start(a.position.x, a.position.z);
				glm::vec2 end(b.x, b.z);
				if (end == start)
					end = glm::vec2(c.x, c.z);
				if (end != start)
					walls.push_back({ start, end, a.normal });
			}
		}
		return walls;
	}

	glm::vec3 EmergencyLightPosition(const aegis::ModelMesh& fixture, const std::vector<WallFace>& walls)
	{
		glm::vec3 low = fixture.vertices.front().position;
		glm::vec3 high = low;
		for (const auto& vertex : fixture.vertices)
		{
			low = glm::min(low, vertex.position);
			high = glm::max(high, vertex.position);
		}
		const glm::vec3 center = (low + high) * 0.5f;
		const glm::vec2 point(center.x, center.z);
		float nearest = std::numeric_limits<float>::max();
		glm::vec3 normal(0.f);
		for (const auto& wall : walls)
		{
			const glm::vec2 edge = wall.end - wall.start;
			const float t = std::clamp(glm::dot(point - wall.start, edge) / glm::dot(edge, edge), 0.f, 1.f);
			const glm::vec2 delta = point - (wall.start + edge * t);
			const float distanceSquared = glm::dot(delta, delta);
			if (distanceSquared < nearest)
			{
				nearest = distanceSquared;
				normal = wall.normal;
			}
		}
		// 첫 복도에서 맞춘 거리만큼 발광 기구를 벽에서 띄워 주변 표면을 비춘다.
		return center + 0.24f * normal;
	}

	bool SetEmergencyLights(GLuint program, const aegis::ModelData& model)
	{
		const auto walls = FindWallFaces(model);
		glUseProgram(program);
		int count = 0;
		for (const auto& mesh : model.meshes)
		{
			if (model.materials[mesh.materialIndex].name != "Steady_emergency_fixture")
				continue;
			const std::string name = "emergencyLightPos[" + std::to_string(count) + "]";
			const GLint location = glGetUniformLocation(program, name.c_str());
			if (location < 0)
			{
				std::cerr << "Missing emergency light uniform: " << name << '\n';
				glUseProgram(0);
				return false;
			}
			const glm::vec3 position = EmergencyLightPosition(mesh, walls);
			glUniform3fv(location, 1, glm::value_ptr(position));
			++count;
		}
		glUniform1i(glGetUniformLocation(program, "emergencyLightCount"), count);
		glUseProgram(0);
		return true;
	}
}

bool CombatMap::Init()
{
	return Init(".");
}

bool CombatMap::Init(const std::filesystem::path& runtimeRoot)
{
	Clear();

	aegis::ModelData model;
	std::string error;
	const std::filesystem::path path = runtimeRoot / "asset/combat_map/obj/combat_map.obj";
	if (!aegis::LoadModel(path, model, error))
	{
		std::cerr << error << '\n';
		return false;
	}
	// 사각방에서 뺀 엄폐물은 올리지 않는다.
	std::erase_if(model.meshes, [](const aegis::ModelMesh& mesh)
		{ return aegis::interlock_asset::IsRemovedCover(mesh.name); });
	for (auto& mesh : model.meshes)
	{
		const auto offset = aegis::interlock_asset::CoverOffset(mesh.name);
		if (offset != glm::vec3(0))
			for (auto& vertex : mesh.vertices)
				vertex.position += offset;
	}

	shaderProgram = LoadShaderProgram(runtimeRoot / "shaders/combat_map.vert", runtimeRoot / "shaders/combat_map.frag");
	if (!shaderProgram)
		return false;

	transformLocation = glGetUniformLocation(shaderProgram, "transform");
	colorLocation = glGetUniformLocation(shaderProgram, "baseColor");
	emissionLocation = glGetUniformLocation(shaderProgram, "emissionColor");
	eyeLocation = glGetUniformLocation(shaderProgram, "eyePos");
	facadeTextureLocation = glGetUniformLocation(shaderProgram, "facadeTexture");
	hasFacadeTextureLocation = glGetUniformLocation(shaderProgram, "hasFacadeTexture");
	doorLightPosLocation = glGetUniformLocation(shaderProgram, "doorLightPos");
	specularLocation = glGetUniformLocation(shaderProgram, "specularColor");
	shininessLocation = glGetUniformLocation(shaderProgram, "shininess");

	if (!UploadMeshes(model, meshes) || !SetEmergencyLights(shaderProgram, model))
	{
		std::cerr << "Could not upload meshes: " << path << '\n';
		Clear();
		return false;
	}
	for (std::size_t i = 0; i < model.meshes.size(); ++i)
	{
		const auto& name = model.meshes[i].name;
		if (name.starts_with("01_"))
			entryMeshes.push_back(i);
		// UploadMeshes는 모델 메시 순서 그대로 올리므로 같은 번호의 경계 상자를 둔다.
		MeshBounds bounds{ model.meshes[i].vertices.front().position, model.meshes[i].vertices.front().position };
		for (const auto& vertex : model.meshes[i].vertices)
		{
			bounds.low = glm::min(bounds.low, vertex.position);
			bounds.high = glm::max(bounds.high, vertex.position);
		}
		meshBounds.push_back(bounds);
	}
	return true;
}

namespace
{
	// 시야 절두체의 여섯 평면(ax + by + cz + d >= 0이 안쪽). 행렬의 행을 더하고 빼서 얻는다.
	std::array<glm::vec4, 6> FrustumPlanes(const glm::mat4& scene)
	{
		const glm::vec4 row0(scene[0][0], scene[1][0], scene[2][0], scene[3][0]);
		const glm::vec4 row1(scene[0][1], scene[1][1], scene[2][1], scene[3][1]);
		const glm::vec4 row2(scene[0][2], scene[1][2], scene[2][2], scene[3][2]);
		const glm::vec4 row3(scene[0][3], scene[1][3], scene[2][3], scene[3][3]);
		return { row3 + row0, row3 - row0, row3 + row1, row3 - row1, row3 + row2, row3 - row2 };
	}

	// 상자가 어느 한 평면의 완전히 바깥이면 화면에 보이지 않는다. 애매하면 그린다.
	bool BoxVisible(const std::array<glm::vec4, 6>& planes, const glm::vec3& low, const glm::vec3& high)
	{
		for (const auto& plane : planes)
		{
			const glm::vec3 farthest(plane.x >= 0.f ? high.x : low.x,
				plane.y >= 0.f ? high.y : low.y,
				plane.z >= 0.f ? high.z : low.z);
			if (plane.x * farthest.x + plane.y * farthest.y + plane.z * farthest.z + plane.w < 0.f)
				return false;
		}
		return true;
	}
}

void CombatMap::Draw(const glm::mat4& scene, const glm::vec3& eye, bool entryOnly, GLuint entranceTexture) const
{
	// 맵 OBJ는 월드 위치로 제작돼 모델 행렬은 단위 행렬이다.
	glUseProgram(shaderProgram);
	const bool renderFacade = entranceTexture != 0;
	glUniform1i(hasFacadeTextureLocation, renderFacade);
	if (renderFacade)
	{
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, entranceTexture);
		glUniform1i(facadeTextureLocation, 0);
	}
	glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(scene));
	glUniform3fv(eyeLocation, 1, glm::value_ptr(eye));
	// 첫 복도 문틀 위 청회색 등.
	glUniform3f(doorLightPosLocation, 0.f, 3.11f, -17.73f);
	// 맵 전체(메시 800여 개)를 매 프레임 그리지 않고 시야 밖 메시는 건너뛴다. 보이는 결과는 같다.
	const std::array<glm::vec4, 6> planes = FrustumPlanes(scene);
	// 닫힌 격납고 뒤의 전투 구역은 첫 복도까지만 그린다.
	if (entryOnly && !entryMeshes.empty())
	{
		for (std::size_t meshIndex : entryMeshes)
			DrawVisibleMesh(meshIndex, planes);
	}
	else
	{
		for (std::size_t meshIndex = 0; meshIndex < meshes.size(); ++meshIndex)
			DrawVisibleMesh(meshIndex, planes);
	}
	if (renderFacade)
		glBindTexture(GL_TEXTURE_2D, 0);
	glBindVertexArray(0);
}

void CombatMap::DrawVisibleMesh(std::size_t meshIndex, const std::array<glm::vec4, 6>& planes) const
{
	const MeshBounds& bounds = meshBounds[meshIndex];
	if (!BoxVisible(planes, bounds.low, bounds.high))
		return;

	const RenderMesh& mesh = meshes[meshIndex];
	glUniform3fv(colorLocation, 1, glm::value_ptr(mesh.color));
	glUniform3fv(emissionLocation, 1, glm::value_ptr(mesh.emission));
	glUniform3fv(specularLocation, 1, glm::value_ptr(mesh.specular));
	glUniform1f(shininessLocation, mesh.shininess);
	mesh.Draw();
}

void CombatMap::Clear()
{
	entryMeshes.clear();
	meshBounds.clear();
	ClearMeshes(meshes);

	if (shaderProgram)
	{
		glUseProgram(0);
		glDeleteProgram(shaderProgram);
		shaderProgram = 0;
	}
}
