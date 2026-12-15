#pragma once

#include <glm/mat4x4.hpp>
#include <Dawn/Core/EnvironmentSettings.h>

namespace Dawn
{
	// Forward declarations
	class Shader;

	class Skybox
	{
	public:
		Skybox();
		~Skybox();

		void Sync(const SkyboxSettings& skyboxSettings);
		void Render(const glm::mat4& view, const glm::mat4 projection);

	private:
		void SetupCubeVAO();
		void SetupCubemap();

	private:
		unsigned int mCubeVAO = 0;
		unsigned int mCubeVBO = 0;
		unsigned int mCubeEBO = 0;
		unsigned int mCubeMapId = 0;

		SkyboxSettings mSettings;

		Shader* mShader = nullptr;
	};
}