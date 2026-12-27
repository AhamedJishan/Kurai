#pragma once

#include <vector>
#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

namespace Dawn
{
	// Forward declarations
	class Shader;
	class MeshRenderer;

	class ShadowMapPass
	{
	public:
		ShadowMapPass() = default;
		~ShadowMapPass();

		void Init(float maxShadowDistance, unsigned int cascadeCount, glm::uvec2 resolution = {1024u, 1024u});
		// FOV in degrees
		void Update(const glm::mat4& camView, const glm::mat4& camProjection, const glm::vec3& lightDir);
		void Render(const std::vector<MeshRenderer*>& meshRenderers);

		void BindDepthTexture(unsigned int slot = 0);
		const std::vector<glm::mat4>& GetLightSpaceMatrices() const;
		unsigned int GetCascadeCount() const;
		std::vector<float> GetCascadeEndDistances() const;

	private:
		void BuildCascadeSplits(float camNearPlane, float camFarPlane);
		// Stores corners as (Near, Far) pairs. Like: N,F,N,F,N,F,N,F
		std::vector<glm::vec4> GetFrustumCornersInWorldSpace(const glm::mat4& invViewProjectionMatrix);

	private:
		unsigned int mFBO = 0;
		unsigned int mDepthTexture = 0;
		glm::uvec2 mResolution = { 1024u, 1024u };

		Shader* mShadowmapShader = nullptr;
		std::vector<glm::mat4> mLightSpaceMatrices;
		std::vector<float> mCascadeEndDistances;

		unsigned int mCascadeCount = 1u;
		float mMaxShadowDistance;
		// controls the blend between linear and logarithmic cascadeSplits.
		const float mCascadeSplitLambda = 0.7f;
		// to prevent missing shadows from objects that sit between the light and the camera's frustum slice
		const float mCasterMarginZ = 10.0f;
	};
}