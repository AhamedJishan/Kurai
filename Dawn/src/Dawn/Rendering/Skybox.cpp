#include "Skybox.h"

#include <memory>
#include <glad/glad.h>
#include <Dawn/Utils/Log.h>
#include <Dawn/Rendering/Image.h>
#include <Dawn/Asset/Assets.h>

namespace Dawn
{
	Skybox::Skybox()
	{
		SetupCubeVAO();
		SetupCubemap();
		mShader = Assets::GetShader("Assets/Shaders/skybox.glsl");
	}

	Skybox::~Skybox()
	{
		if (mCubeVAO != 0)
			glDeleteVertexArrays(1, &mCubeVAO);
		if (mCubeVBO != 0)
			glDeleteBuffers(1, &mCubeVBO);
		if (mCubeEBO != 0)
			glDeleteBuffers(1, &mCubeEBO);
		if (mCubeMapId != 0)
			glDeleteTextures(1, &mCubeMapId);
	}

	void Skybox::Sync(const SkyboxSettings& skyboxSettings)
	{
		if (mSettings == skyboxSettings) return;
		mSettings = skyboxSettings;
		if (!mSettings.enabled) return;

		std::vector<std::unique_ptr<Image>> faces(SKYBOX_NUM_FACES);
		int baselineSize = 0;
		for (unsigned int i = 0; i < SKYBOX_NUM_FACES; i++)
		{
			if (mSettings.faces[i].empty()) continue;

			auto img = std::make_unique<Image>(mSettings.faces[i], false, 3);

			if (!img->IsValid())
				continue;

			if (img->GetWidth() != img->GetHeight()) {
				LOG_ERROR("Skybox face '%s' is not square", mSettings.faces[i].c_str());
				continue;
			}

			if (baselineSize == 0)
				baselineSize = img->GetWidth();

			if (img->GetWidth() != baselineSize)
			{
				LOG_ERROR("Skybox face '%s' size '%d' != baseline size '%d'", 
					mSettings.faces[i].c_str(), img->GetWidth(), baselineSize);
				continue;
			}

			faces[i] = std::move(img);
		}

		if (baselineSize == 0) baselineSize = 1;
		std::vector<unsigned char> invalidTextureData(baselineSize * baselineSize * 3);
		for (unsigned int i = 0; i < (baselineSize * baselineSize); i++)
		{
			invalidTextureData[i * 3 + 0] = 255;
			invalidTextureData[i * 3 + 1] = 0;
			invalidTextureData[i * 3 + 2] = 255;
		}

		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glBindTexture(GL_TEXTURE_CUBE_MAP, mCubeMapId);
		for (unsigned int i = 0; i < SKYBOX_NUM_FACES; i++)
		{
			if (faces[i])
				glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB8, baselineSize, baselineSize, 0, GL_RGB, GL_UNSIGNED_BYTE, faces[i]->GetData());
			else
				glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB8, baselineSize, baselineSize, 0, GL_RGB, GL_UNSIGNED_BYTE, invalidTextureData.data());
		}
		glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	}

	void Skybox::Render(const glm::mat4& view, const glm::mat4 projection)
	{
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_CUBE_MAP, mCubeMapId);

		mShader->Bind();
		mShader->SetInt("u_Cubemap", 0);
		mShader->SetMat4("u_View", view);
		mShader->SetMat4("u_Projection", projection);

		glDepthFunc(GL_LEQUAL);
		glDepthMask(GL_FALSE);
		glBindVertexArray(mCubeVAO);
		glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, NULL);
		glDepthMask(GL_TRUE);
		glDepthFunc(GL_LESS);
	}

	void Skybox::SetupCubeVAO()
	{
		constexpr float vertices[] = {
            -1.0f, -1.0f, -1.0f,
             1.0f, -1.0f, -1.0f,
             1.0f,  1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,
            -1.0f, -1.0f,  1.0f,
             1.0f, -1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
            -1.0f,  1.0f,  1.0f 
        };

		constexpr unsigned int indices[] = {
            0, 2, 1,
            0, 3, 2,
            4, 5, 6,
            4, 6, 7,
            0, 4, 7,
            0, 7, 3,
            1, 2, 6,
            1, 6, 5,
            0, 1, 5,
            0, 5, 4,
            3, 7, 6,
            3, 6, 2
        };

		glGenVertexArrays(1, &mCubeVAO);
		glGenBuffers(1, &mCubeVBO);
		glGenBuffers(1, &mCubeEBO);

		glBindVertexArray(mCubeVAO);
		glBindBuffer(GL_ARRAY_BUFFER, mCubeVBO);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), &vertices, GL_STATIC_DRAW);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mCubeEBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), &indices, GL_STATIC_DRAW);

		glBindVertexArray(0);
	}

	void Skybox::SetupCubemap()
	{
		glGenTextures(1, &mCubeMapId);
		glBindTexture(GL_TEXTURE_CUBE_MAP, mCubeMapId);

		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

		glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
	}
}