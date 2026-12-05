#pragma once

#include "main/Common.h"
#include "loader/RenderMesh.h"
#include <array>

enum RotorSide
{
	None,
	Left,
	Right
};

namespace aegis::combat { struct EnemyDebris; }

class Drone
{
private:
	enum Part
	{
		Body,
		Sensor,
		LeftFan,
		RightFan,
		Weapon
	};

	std::vector<RenderMesh> meshes;
	std::vector<Part> parts;
	std::array<std::vector<RenderMesh>, 8> debrisMeshes;
	std::vector<std::size_t> eyeMeshes;
	MeshBuffer aimBeam;

	GLuint shaderProgram = 0;
	GLint transformLocation = -1;
	GLint modelLocation = -1;
	GLint colorLocation = -1;
	GLint emissionLocation = -1;
	GLint opacityLocation = -1;
	GLint beamLocation = -1;
	GLint eyeLocation = -1;
	GLint beamEyeLocation = -1;

	std::vector<RotorSide> rotors{};
	const glm::vec3 leftRotorPivot{ -1.02f, 0.04f, -0.02f };
	const glm::vec3 rightRotorPivot{ 1.02f, 0.04f, -0.02f };
	float rotorAngle = 0.f;
public:
	bool Init();
	bool Init(const std::filesystem::path& runtimeRoot);
	void Draw(const glm::mat4& scene, const glm::mat4& model, bool targetAcquired = false,
		bool armed = true, bool staticPose = false, float light = 1.f,
		const glm::mat4& sensor = glm::mat4(1.f), const glm::mat4& weapon = glm::mat4(1.f)) const;
	void DrawDebris(const glm::mat4& scene, const aegis::combat::EnemyDebris& debris, std::size_t piece) const;
	void DrawAimLine(const glm::mat4& scene, const glm::vec3& origin, const glm::vec3& target,
		const glm::vec3& viewer, float reach) const;
	void UpdateRotor(double gameDeltaTime);
	void Reset();
	void Clear();
};
