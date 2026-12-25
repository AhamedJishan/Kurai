#include "Renderer.h"

#include <algorithm>
#include <glad/glad.h>
#include <glm/mat4x4.hpp>
#include "Dawn/Core/Application.h"
#include "Dawn/Asset/Assets.h"
#include "Dawn/Core/Window.h"
#include "Dawn/Core/Actor.h"
#include "Dawn/Core/Scene.h"
#include "Dawn/Core/Components/MeshRenderer.h"
#include <Dawn/Core/Components/Animator.h>
#include "RenderTarget.h"
#include "RenderView.h"
#include "BloomPass.h"
#include "Shader.h"
#include "Material.h"
#include "Mesh.h"
#include "Texture.h"
#include "Skybox.h"

namespace
{
	// Used to set glViewport
	struct FitRect
	{
		glm::ivec2 pos;		// Bottom left corner. Can be negative (Fill)
		glm::ivec2 size;
	};

	FitRect ComputeFitRect(Dawn::RenderView::FitMode fitMode, glm::vec2 src, glm::vec2 dst)
	{
		// Stretch (also the fallback)
		FitRect rect{ glm::ivec2(0, 0), glm::ivec2(dst) };

		switch (fitMode)
		{
		case Dawn::RenderView::FitMode::Fill:
		{
			float scale = glm::max(dst.x / src.x, dst.y / src.y);
			rect.size = glm::ivec2(glm::round(scale * src));
			rect.pos = (glm::ivec2(dst) - rect.size) / 2;
			break;
		}
		case Dawn::RenderView::FitMode::Letterbox:
		{
			float scale = glm::min(dst.x / src.x, dst.y / src.y);
			rect.size = glm::ivec2(glm::round(scale * src));
			rect.pos = (glm::ivec2(dst) - rect.size) / 2;
			break;
		}
		default:
			break;
		}

		return rect;
	}
}

namespace Dawn
{
	Renderer::Renderer()
	{
	}

	Renderer::~Renderer()
	{
		glDeleteVertexArrays(1, &mQuadVAO);
		glDeleteBuffers(1, &mQuadVBO);
		delete mShadowRT;
		delete mSkybox;
	}
	
	bool Renderer::Init(glm::vec2 resolution)
	{
		InitQuad();
		mPostProcessShader = Assets::GetShader("Assets/Shaders/post_process.glsl");
		mSkybox = new Skybox();

		RenderTargetSpecification shadowRTSpec;
		shadowRTSpec.resolution = { 2048, 2048 };
		shadowRTSpec.depthAttachment.emplace();
		shadowRTSpec.depthAttachment->textureFormat = TextureFormat::Depth24;
		shadowRTSpec.depthAttachment->textureConfig.filter = TextureFilter::Linear;
		shadowRTSpec.depthAttachment->textureConfig.wrap = TextureWrap::ClampToBorder;
		shadowRTSpec.depthAttachment->textureConfig.borderColor = {1.0f, 1.0f, 1.0f, 1.0f};
		shadowRTSpec.depthAttachment->textureConfig.compareRefToTexture = true;
		mShadowRT = new RenderTarget(shadowRTSpec);
		mShadowmapShader = Assets::GetShader("Assets/Shaders/shadowmap.glsl");

		return true;
	}
	
	void Renderer::Clear()
	{
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glClear(GL_COLOR_BUFFER_BIT);
	}

	void Renderer::Render(const RenderView* renderView)
	{
		// --- SHADOW MAP DEPTH PASS ---
		mShadowRT->Bind();
		glEnable(GL_DEPTH_TEST);
		glDepthFunc(GL_LEQUAL);
		glClear(GL_DEPTH_BUFFER_BIT);
		glViewport(0, 0, mShadowRT->GetDepthTexture()->GetWidth(), mShadowRT->GetDepthTexture()->GetHeight());
		glm::vec3 lightPosition = -(Application::Get()->GetScene()->GetEnvironmentSettings().directionalLight.direction);
		mLightSpaceMatrix = glm::ortho(-10.0f, 10.0f, -10.0f, 10.0f, 0.1f, 20.0f) * glm::lookAt(lightPosition, glm::vec3(0.0f), glm::vec3(0, 1, 0));
		mShadowmapShader->Bind();
		mShadowmapShader->SetMat4("u_LightSpace", mLightSpaceMatrix);
		for (const MeshRenderer* meshRenderer : mMeshRenderers)
		{
			mShadowmapShader->SetMat4("u_Model", meshRenderer->GetOwner()->GetTransform().ToMatrix());
			for (const Mesh* mesh : meshRenderer->GetMeshes())
			{
				mesh->Bind();
				glDrawElements(GL_TRIANGLES, mesh->GetIndexCount(), GL_UNSIGNED_INT, 0);
			}
		}
		glDepthFunc(GL_LESS);

		// --- HDR RENDER PASS ---
		const RenderTarget* hdrTarget = renderView->GetHdrRenderTarget();
		hdrTarget->Bind();
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glBlendEquation(GL_FUNC_ADD);
		glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glViewport(0, 0, hdrTarget->GetResolution().x, hdrTarget->GetResolution().y);
		DrawScene(renderView->GetCameraPosition(), renderView->GetViewMatrix(), renderView->GetProjectionMatrix());

		// --- BLOOM PASS ---
		renderView->GetBloomPass()->Render(
			hdrTarget->GetColorTexture()->GetId(), 
			mQuadVAO, 
			Application::Get()->GetScene()->GetEnvironmentSettings().bloomRadius);

		// --- POST PROCESS QUAD TO SCREEN ---
		mPostProcessShader->Bind();
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, hdrTarget->GetColorTexture()->GetId());
		mPostProcessShader->SetInt("u_HDRTexture", 0);

		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, renderView->GetBloomPass()->GetBloomTextureId());
		mPostProcessShader->SetInt("u_BloomTexture", 1);
		mPostProcessShader->SetFloat("u_BloomStrength", Application::Get()->GetScene()->GetEnvironmentSettings().bloomStrength);

		glm::vec2 dstSize;
		if (renderView->RendersToScreen())
		{
			int x, y;
			Application::Get()->GetWindow()->GetFrameBufferSize(x, y);
			dstSize = glm::vec2(x, y);
			glBindFramebuffer(GL_FRAMEBUFFER, 0);
		}
		else
		{
			dstSize = glm::vec2(renderView->GetOutputResolution());
			renderView->GetOutputRenderTarget()->Bind();
		}
		FitRect rect = ComputeFitRect(renderView->GetFitMode(), glm::vec2(renderView->GetRenderResolution()), dstSize);
		glViewport(rect.pos.x, rect.pos.y, rect.size.x, rect.size.y);

		glDisable(GL_BLEND);
		glDisable(GL_DEPTH_TEST);
		glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT);
		DrawQuad();

		glBindFramebuffer(GL_FRAMEBUFFER, 0);
	}

	void Renderer::DrawScene(const glm::vec3& viewPosition, const glm::mat4& view, const glm::mat4& projection)
	{
		const EnvironmentSettings& environmentSettings = Application::Get()->GetScene()->GetEnvironmentSettings();

		for (MeshRenderer* meshRenderer : mMeshRenderers)
		{
			const std::vector<Mesh*>& meshes = meshRenderer->GetMeshes();
			const std::vector<Material*>& materials = meshRenderer->GetMaterials();
			for (Mesh* mesh : meshes)
			{
				glm::mat4 modelMatrix = meshRenderer->GetOwner()->GetTransform().ToMatrix();

				Material* mat = materials[mesh->GetMaterialIndex()];
				Animator* animator = meshRenderer->GetOwner()->GetComponent<Animator>();
				MeshType meshType = mesh->GetMeshType();

				bool skinned = (meshType == MeshType::Skinned) && (animator != nullptr);

				Shader* shader = Assets::GetShader(mat->GetName(), skinned);
				
				shader->Bind();
				mat->Apply(shader);
				mesh->Bind();

				mShadowRT->GetDepthTexture()->Bind(0);
				shader->SetInt("u_Shadowmap", 0);

				shader->SetMat4("u_Model", modelMatrix);
				shader->SetMat4("u_View", view);
				shader->SetMat4("u_Projection", projection);
				shader->SetMat4("u_LightSpace", mLightSpaceMatrix);

				if (skinned)
					shader->SetMat4s("u_MatrixPalette", animator->GetMatrixPalette());

				shader->SetFloat("u_FogDensity", environmentSettings.fogDensity);
				shader->SetVec3("u_FogColor", environmentSettings.fogColor);
				shader->SetVec3("u_ViewPosition", viewPosition);
				shader->SetVec3("u_AmbientColor", environmentSettings.ambientColor);
				shader->SetVec3("u_DirectionalLightColor", environmentSettings.directionalLight.color);
				shader->SetVec3("u_DirectionalLightDirection", environmentSettings.directionalLight.direction);
				shader->SetFloat("u_DirectionalLightIntensity", environmentSettings.directionalLight.intensity);

				glDrawElements(GL_TRIANGLES, mesh->GetIndexCount(), GL_UNSIGNED_INT, NULL);
			}
		}

		// Skybox
		if (environmentSettings.skybox.enabled)
		{
			mSkybox->Sync(environmentSettings.skybox);
			mSkybox->Render(view, projection);
		}
	}

	void Renderer::InitQuad()
	{
		float vertices[] = {
			// positions        // texcoords
			-1.0f,  1.0f, 0.0f,  0.0f, 1.0f,
			-1.0f, -1.0f, 0.0f,  0.0f, 0.0f,
			 1.0f,  1.0f, 0.0f,  1.0f, 1.0f,
			 1.0f, -1.0f, 0.0f,  1.0f, 0.0f,
		};
		glGenVertexArrays(1, &mQuadVAO);
		glGenBuffers(1, &mQuadVBO);
		glBindVertexArray(mQuadVAO);
		glBindBuffer(GL_ARRAY_BUFFER, mQuadVBO);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
	}

	void Renderer::DrawQuad()
	{
		glBindVertexArray(mQuadVAO);
		glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	}

	void Renderer::AddMeshRenderer(MeshRenderer* meshRenderer)
	{
		mMeshRenderers.push_back(meshRenderer);
	}
	
	void Renderer::RemoveMeshRenderer(MeshRenderer* meshRenderer)
	{
		auto it = std::find(mMeshRenderers.begin(), mMeshRenderers.end(), meshRenderer);
		if (it != mMeshRenderers.end())
			mMeshRenderers.erase(it);
	}
}