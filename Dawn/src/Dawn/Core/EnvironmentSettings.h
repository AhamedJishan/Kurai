#pragma once

#include <glm/vec3.hpp>
#include <array>
#include <string>

namespace Dawn
{
	static const int SKYBOX_NUM_FACES = 6;

	struct SkyboxSettings
	{
		bool enabled = false;
		// The order should be: right, left, top, bottom, front and back
		std::array<std::string, SKYBOX_NUM_FACES> faces;

		bool operator==(const SkyboxSettings& other) const { return enabled == other.enabled && faces == other.faces; }
		bool operator!=(const SkyboxSettings& other) const { return !(*this == other); }
	};

	struct EnvironmentSettings
	{
		// Default 1.0f
		float bloomRadius = 1.0f;
		// Default 0.01f
		float bloomStrength = 0.01f;

		float fogDensity = 0.0f;
		glm::vec3 fogColor = glm::vec3(1);

		glm::vec3 ambientColor = glm::vec3(0.2f);

		struct DirectionalLight
		{
			glm::vec3 direction = glm::vec3(-1);
			glm::vec3 color = glm::vec3(1);
			float intensity = 1.0f;
		} directionalLight;

		SkyboxSettings skybox;
	};
}