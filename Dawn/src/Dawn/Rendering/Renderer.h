#pragma once

#include <memory>
#include <vector>
#include <glm/vec2.hpp>
#include <glm/mat4x4.hpp>

#include "ShadowMapPass.h"

namespace Dawn
{
	// Forward declaration
	class MeshRenderer;
	class Shader;
	class RenderView;
	class Skybox;

	class Renderer
	{
	public:
		Renderer();
		~Renderer();

		bool Init(glm::vec2 resolution);

		void Clear();
		void Render(const RenderView* renderView);

		void AddMeshRenderer(MeshRenderer* meshRenderer);		// To be called by Constructor of MeshRenderer
		void RemoveMeshRenderer(MeshRenderer* meshRenderer);	// To be called by Destructor of MeshRenderer

	private:
		void DrawScene(const glm::vec3& viewPosition, const glm::mat4& view, const glm::mat4& projection);
		void InitQuad();
		void DrawQuad();

	private:
		std::vector<MeshRenderer*> mMeshRenderers;

		unsigned int mQuadVAO = 0, mQuadVBO = 0;
		Shader* mPostProcessShader = nullptr;

		std::unique_ptr<Skybox> mSkybox = nullptr;
		ShadowMapPass mShadowMapPass;
	};
}