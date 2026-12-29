#include "ShadowMapPass.h"

#include <limits>
#include <algorithm>
#include <glad/glad.h>
#include <Dawn/Utils/Log.h>
#include <Dawn/Asset/Assets.h>
#include <Dawn/Core/Components/Camera.h>
#include <Dawn/Core/Components/Animator.h>
#include <Dawn/Core/Components/MeshRenderer.h>
#include <Dawn/Core/Actor.h>
#include "RenderTarget.h"
#include "Shader.h"
#include "Material.h"

namespace Dawn
{
	ShadowMapPass::~ShadowMapPass()
	{
		glDeleteFramebuffers(1, &mFBO);
		glDeleteTextures(1, &mDepthTexture);
	}

	void ShadowMapPass::Init(float maxShadowDistance, unsigned int cascadeCount, glm::uvec2 resolution)
	{
		if (cascadeCount == 0u)
		{
			LOG_ERROR("Cascade count can't be 0. Using 1 instead.");
			cascadeCount = 1u;
		}

		mMaxShadowDistance = maxShadowDistance;
		mCascadeCount = cascadeCount;
		mResolution = resolution;

		glGenFramebuffers(1, &mFBO);

		glGenTextures(1, &mDepthTexture);
		glBindTexture(GL_TEXTURE_2D_ARRAY, mDepthTexture);
		glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT24, mResolution.x, mResolution.y, mCascadeCount, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
		glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
		glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
		glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
		glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

		constexpr float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
		glTexParameterfv(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BORDER_COLOR, borderColor);

		glBindFramebuffer(GL_FRAMEBUFFER, mFBO);
		glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, mDepthTexture, 0);
		glDrawBuffer(GL_NONE);
		glReadBuffer(GL_NONE);

		int fboStatus = glCheckFramebufferStatus(GL_FRAMEBUFFER);
		if (fboStatus != GL_FRAMEBUFFER_COMPLETE)
			LOG_ERROR("Incomplete ShadowMap Framebuffer!");
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
	}

	void ShadowMapPass::Update(const glm::mat4& camView, const glm::mat4& camProjection, const glm::vec3& lightDir)
	{
		const float A = camProjection[2][2];
		const float B = camProjection[3][2];
		float camNearPlane = B / (A - 1.0f);
		float camFarPlane = B / (A + 1.0f);

		BuildCascadeSplits(camNearPlane, camFarPlane);

		mLightSpaceMatrices.resize(mCascadeCount);

		std::vector<glm::vec4> camFrustumCornersInWorldSpace = GetFrustumCornersInWorldSpace(glm::inverse(camProjection * camView));

		float sliceNear = camNearPlane;
		for (int i = 0; i < mCascadeCount; i++)
		{
			const float sliceFar = mCascadeEndDistances[i];
			const float tNear = (sliceNear - camNearPlane) / (camFarPlane - camNearPlane);
			const float tFar = (sliceFar - camNearPlane) / (camFarPlane - camNearPlane);

			sliceNear = sliceFar;	// for next iteration

			std::vector<glm::vec4> cascadeSliceFrustumCorners(8);
			for (int cornerIdx = 0; cornerIdx < camFrustumCornersInWorldSpace.size(); cornerIdx += 2)
			{
				// GetFrustumCornersInWorldSpace() should return in (Near, Far) pairs
				cascadeSliceFrustumCorners[cornerIdx] = glm::mix(camFrustumCornersInWorldSpace[cornerIdx], camFrustumCornersInWorldSpace[cornerIdx + 1], tNear);
				cascadeSliceFrustumCorners[cornerIdx + 1] = glm::mix(camFrustumCornersInWorldSpace[cornerIdx], camFrustumCornersInWorldSpace[cornerIdx + 1], tFar);
			}

			// get center of frustum in world space
			glm::vec3 frustumCenter(0.0f);
			for (const glm::vec4& point : cascadeSliceFrustumCorners)
				frustumCenter += glm::vec3(point);
			frustumCenter /= static_cast<float>(cascadeSliceFrustumCorners.size());

			// Light view projection
			glm::mat4 lightViewMat = glm::lookAt(frustumCenter - lightDir, frustumCenter, glm::vec3(0.0f, 1.0f, 0.0f));

			// min/max in light space
			float minX = std::numeric_limits<float>::max();
			float maxX = std::numeric_limits<float>::lowest();
			float minY = std::numeric_limits<float>::max();
			float maxY = std::numeric_limits<float>::lowest();
			float minZ = std::numeric_limits<float>::max();
			float maxZ = std::numeric_limits<float>::lowest();
			for (const glm::vec4& point : cascadeSliceFrustumCorners)
			{
				const glm::vec3 lightSpacePos = lightViewMat * point;
				minX = std::min(minX, lightSpacePos.x);
				maxX = std::max(maxX, lightSpacePos.x);
				minY = std::min(minY, lightSpacePos.y);
				maxY = std::max(maxY, lightSpacePos.y);
				minZ = std::min(minZ, lightSpacePos.z);
				maxZ = std::max(maxZ, lightSpacePos.z);
			}

			// Light ortho projection
			glm::mat4 lightOrthoProjMat = glm::ortho(minX, maxX, minY, maxY, -maxZ - mCasterMarginZ, -minZ);

			// Set the LightSpace Matrix
			mLightSpaceMatrices[i] = lightOrthoProjMat * lightViewMat;
		}
	}

	void ShadowMapPass::Render(const std::vector<MeshRenderer*>& meshRenderers)
	{
		if (mCascadeEndDistances.empty())
			return;

		glBindFramebuffer(GL_FRAMEBUFFER, mFBO);
		glEnable(GL_DEPTH_TEST);
		glDepthFunc(GL_LEQUAL);
		glClear(GL_DEPTH_BUFFER_BIT);
		glViewport(0, 0, mResolution.x, mResolution.y);

		for (const MeshRenderer* meshRenderer : meshRenderers)
		{
			const Animator* animator = meshRenderer->GetOwner()->GetComponent<Animator>();
			const std::vector<Mesh*>& meshes = meshRenderer->GetMeshes();
			const std::vector<Material*>& materials = meshRenderer->GetMaterials();

			for (const Mesh* mesh : meshes)
			{
				bool skinned = (mesh->GetMeshType() == MeshType::Skinned) && (animator != nullptr);

				const Material* mat = materials[mesh->GetMaterialIndex()];
				const Shader* shader = Assets::GetShader("Assets/Shaders/shadowmap.glsl",
					skinned,
					{
						"CASCADE_COUNT " + std::to_string(GetCascadeCount()),
						"MAX_VERTICES " + std::to_string(GetCascadeCount() * 3)
					});
				shader->Bind();
				shader->SetMat4s("u_LightSpaceMatrices", mLightSpaceMatrices);
				shader->SetMat4("u_Model", meshRenderer->GetOwner()->GetTransform().ToMatrix());
				if (skinned)
					shader->SetMat4s("u_MatrixPalette", animator->GetMatrixPalette());
				mesh->Bind();
				glDrawElements(GL_TRIANGLES, mesh->GetIndexCount(), GL_UNSIGNED_INT, 0);
			}
		}
		glDepthFunc(GL_LESS);
	}
	
	void ShadowMapPass::BindDepthTexture(unsigned int slot)
	{
		glActiveTexture(GL_TEXTURE0 + slot);
		glBindTexture(GL_TEXTURE_2D_ARRAY, mDepthTexture);
	}

	const std::vector<glm::mat4>& ShadowMapPass::GetLightSpaceMatrices() const
	{
		return mLightSpaceMatrices;
	}

	unsigned int ShadowMapPass::GetCascadeCount() const
	{
		return mCascadeEndDistances.size();
	}

	std::vector<float> ShadowMapPass::GetCascadeEndDistances() const
	{
		return mCascadeEndDistances;
	}

	void ShadowMapPass::BuildCascadeSplits(float camNearPlane, float camFarPlane)
	{
		mCascadeEndDistances.resize(mCascadeCount);

		float shadowFar = glm::min(mMaxShadowDistance, camFarPlane);
		for (int i = 1; i <= mCascadeCount; i++)
		{
			float cascadeFraction = static_cast<float>(i) / mCascadeCount;
			float linearSplit = camNearPlane + (shadowFar - camNearPlane) * cascadeFraction;
			float logarithmicSplit = camNearPlane * std::pow(shadowFar / camNearPlane, cascadeFraction);
			mCascadeEndDistances[i - 1] = glm::mix(linearSplit, logarithmicSplit, mCascadeSplitLambda);
		}
	}

	std::vector<glm::vec4> ShadowMapPass::GetFrustumCornersInWorldSpace(const glm::mat4& invViewProjectionMatrix)
	{
		std::vector<glm::vec4> frustumCorners;
		for (unsigned int x = 0; x <= 1; x++)
		{
			for (unsigned int y = 0; y <= 1; y++)
			{
				for (unsigned int z = 0; z <= 1; z++)
				{
					const glm::vec4 point = invViewProjectionMatrix * glm::vec4(2.0f * x - 1.0f, 2.0f * y - 1.0f, 2.0f * z - 1.0f, 1.0f);
					frustumCorners.push_back(point / point.w);
				}
			}
		}
		return frustumCorners;
	}
}