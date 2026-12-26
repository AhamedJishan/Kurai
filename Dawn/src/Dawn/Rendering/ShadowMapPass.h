#pragma once

#include <memory>
#include <vector>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

namespace Dawn
{
	// Forward declarations
	class RenderTarget;
	class Shader;
	class MeshRenderer;
	class Texture;

	class ShadowMapPass
	{
	public:
		ShadowMapPass() = default;

		void Init();
		void Render(const std::vector<MeshRenderer*>& meshRenderers, const glm::vec3& lightDirection);

		const Texture* GetDepthTexture() const;
		const glm::mat4& GetLightSpaceMatrix() const;

	private:
		std::unique_ptr<RenderTarget> mShadowRT = nullptr;

		Shader* mShadowmapShader = nullptr;
		glm::mat4 mLightSpaceMatrix;
	};
}