#include "ShadowMapPass.h"

#include <glad/glad.h>
#include <Dawn/Asset/Assets.h>
#include <Dawn/Core/Components/MeshRenderer.h>
#include <Dawn/Core/Actor.h>
#include "RenderTarget.h"
#include "Shader.h"

namespace Dawn
{
	void ShadowMapPass::Init()
	{
		RenderTargetSpecification shadowRTSpec;
		shadowRTSpec.resolution = { 2048, 2048 };
		shadowRTSpec.depthAttachment.emplace();
		shadowRTSpec.depthAttachment->textureFormat = TextureFormat::Depth24;
		shadowRTSpec.depthAttachment->textureConfig.filter = TextureFilter::Linear;
		shadowRTSpec.depthAttachment->textureConfig.wrap = TextureWrap::ClampToBorder;
		shadowRTSpec.depthAttachment->textureConfig.borderColor = { 1.0f, 1.0f, 1.0f, 1.0f };
		shadowRTSpec.depthAttachment->textureConfig.compareRefToTexture = true;

		mShadowRT = std::make_unique<RenderTarget>(shadowRTSpec);
		mShadowmapShader = Assets::GetShader("Assets/Shaders/shadowmap.glsl");
	}

	void ShadowMapPass::Render(const std::vector<MeshRenderer*>& meshRenderers, const glm::vec3& lightDirection)
	{
		mShadowRT->Bind();
		glEnable(GL_DEPTH_TEST);
		glDepthFunc(GL_LEQUAL);
		glClear(GL_DEPTH_BUFFER_BIT);
		glViewport(0, 0, mShadowRT->GetDepthTexture()->GetWidth(), mShadowRT->GetDepthTexture()->GetHeight());

		glm::vec3 lightPosition = -lightDirection;
		mLightSpaceMatrix = glm::ortho(-10.0f, 10.0f, -10.0f, 10.0f, 0.1f, 20.0f) * glm::lookAt(lightPosition, glm::vec3(0.0f), glm::vec3(0, 1, 0));
		mShadowmapShader->Bind();
		mShadowmapShader->SetMat4("u_LightSpace", mLightSpaceMatrix);
		for (const MeshRenderer* meshRenderer : meshRenderers)
		{
			mShadowmapShader->SetMat4("u_Model", meshRenderer->GetOwner()->GetTransform().ToMatrix());
			for (const Mesh* mesh : meshRenderer->GetMeshes())
			{
				mesh->Bind();
				glDrawElements(GL_TRIANGLES, mesh->GetIndexCount(), GL_UNSIGNED_INT, 0);
			}
		}
		glDepthFunc(GL_LESS);
	}

	const Texture* ShadowMapPass::GetDepthTexture() const
	{
		return mShadowRT->GetDepthTexture();
	}
	
	const glm::mat4& ShadowMapPass::GetLightSpaceMatrix() const
	{
		return mLightSpaceMatrix;
	}
}