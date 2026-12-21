#pragma once

#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

namespace Dawn
{
	enum class TextureFormat
	{
		R8,
		RG8,
		RGB8,
		RGBA8,

		R16F,
		RG16F,
		RGB16F,
		RGBA16F,
		RGBA32F,

		R11G11B10F,

		Depth24,
		Depth32F
	};

	enum class TextureFilter { Linear, Nearest };
	enum class TextureWrap { Repeat, ClampToEdge, ClampToBorder };

	struct TextureConfig
	{
		TextureFilter filter = TextureFilter::Linear;
		TextureWrap wrap = TextureWrap::Repeat;
		glm::vec4 borderColor = glm::vec4(0.0f);
		bool mipmap = false;
		bool compareRefToTexture = false;
	};

	class Texture
	{
	public:
		Texture(const class Image* image, const TextureConfig& config = {});
		Texture(int width, int height, TextureFormat textureFormat, const TextureConfig& config = {});
		~Texture();

		void Bind(int slot = 0) const;

		bool IsValid() const { return mId != 0; }
		unsigned int GetId() const { return mId; }
		int GetWidth() const { return mWidth; }
		int GetHeight() const { return mHeight; }

		void Resize(const glm::vec2& size);

	private:
		bool Load(const class Image* image, const TextureConfig& config);

	private:
		unsigned int mId = 0;

		int mWidth = 0;
		int mHeight = 0;
		int mNumChannels = 0;
		bool mIsImageTexture;
		TextureFormat mTextureFormat;
	};
}