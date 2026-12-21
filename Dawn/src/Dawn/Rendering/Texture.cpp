#include "Texture.h"
#include "Dawn/Utils/Log.h"

#include <glm/gtc/type_ptr.hpp>
#include <glad/glad.h>
#include <Dawn/Rendering/Image.h>

namespace Dawn
{
	// --- OPENGL HELPERS ---
	namespace 
	{
		GLint ToGlTextureFilter(TextureFilter textureFilter, bool mipmap = false)
		{
			if (textureFilter == TextureFilter::Linear) return mipmap ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR;
			if (textureFilter == TextureFilter::Nearest) return mipmap ? GL_NEAREST_MIPMAP_NEAREST : GL_NEAREST;

			LOG_ERROR("Invalid TextureFilter");
			return mipmap ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR;
		}

		GLint ToGlTextureWrap(TextureWrap wrap)
		{
			if (wrap == TextureWrap::Repeat) return GL_REPEAT;
			if (wrap == TextureWrap::ClampToEdge) return GL_CLAMP_TO_EDGE;
			if (wrap == TextureWrap::ClampToBorder) return GL_CLAMP_TO_BORDER;

			LOG_ERROR("Invalid Texture wrap mode");
			return GL_REPEAT;
		}

		GLint ToGlInternalFormat(TextureFormat textureFormat)
		{
			if (textureFormat == TextureFormat::R8) return GL_R8;
			if (textureFormat == TextureFormat::RG8) return GL_RG8;
			if (textureFormat == TextureFormat::RGB8) return GL_RGB8;
			if (textureFormat == TextureFormat::RGBA8) return GL_RGBA8;
			if (textureFormat == TextureFormat::R16F) return GL_R16F;
			if (textureFormat == TextureFormat::RG16F) return GL_RG16F;
			if (textureFormat == TextureFormat::RGB16F) return GL_RGB16F;
			if (textureFormat == TextureFormat::RGBA16F) return GL_RGBA16F;
			if (textureFormat == TextureFormat::RGBA32F) return GL_RGBA32F;
			if (textureFormat == TextureFormat::R11G11B10F) return GL_R11F_G11F_B10F;
			if (textureFormat == TextureFormat::Depth24) return GL_DEPTH_COMPONENT24;
			if (textureFormat == TextureFormat::Depth32F) return GL_DEPTH_COMPONENT32F;

			LOG_ERROR("Unknown TextureFormat");
			return GL_RGB8;
		}

		GLenum ToGlFormat(TextureFormat textureFormat)
		{
			if (textureFormat == TextureFormat::R8) return GL_RED;
			if (textureFormat == TextureFormat::RG8) return GL_RG;
			if (textureFormat == TextureFormat::RGB8) return GL_RGB;
			if (textureFormat == TextureFormat::RGBA8) return GL_RGBA;
			if (textureFormat == TextureFormat::R16F) return GL_RED;
			if (textureFormat == TextureFormat::RG16F) return GL_RG;
			if (textureFormat == TextureFormat::RGB16F) return GL_RGB;
			if (textureFormat == TextureFormat::RGBA16F) return GL_RGBA;
			if (textureFormat == TextureFormat::RGBA32F) return GL_RGBA;
			if (textureFormat == TextureFormat::R11G11B10F) return GL_RGB;
			if (textureFormat == TextureFormat::Depth24) return GL_DEPTH_COMPONENT;
			if (textureFormat == TextureFormat::Depth32F) return GL_DEPTH_COMPONENT;

			LOG_ERROR("Unknown TextureFormat");
			return GL_RGB;
		}

		GLenum ToGlType(TextureFormat textureFormat)
		{
			if (textureFormat == TextureFormat::R8) return GL_UNSIGNED_BYTE;
			if (textureFormat == TextureFormat::RG8) return GL_UNSIGNED_BYTE;
			if (textureFormat == TextureFormat::RGB8) return GL_UNSIGNED_BYTE;
			if (textureFormat == TextureFormat::RGBA8) return GL_UNSIGNED_BYTE;
			if (textureFormat == TextureFormat::R16F) return GL_FLOAT;
			if (textureFormat == TextureFormat::RG16F) return GL_FLOAT;
			if (textureFormat == TextureFormat::RGB16F) return GL_FLOAT;
			if (textureFormat == TextureFormat::RGBA16F) return GL_FLOAT;
			if (textureFormat == TextureFormat::RGBA32F) return GL_FLOAT;
			if (textureFormat == TextureFormat::R11G11B10F) return GL_FLOAT;
			if (textureFormat == TextureFormat::Depth24) return GL_UNSIGNED_INT;
			if (textureFormat == TextureFormat::Depth32F) return GL_FLOAT;

			LOG_ERROR("Unknown TextureFormat");
			return GL_UNSIGNED_BYTE;
		}

		bool IsDepthFormat(TextureFormat format)
		{
			if (format == TextureFormat::Depth24 || format == TextureFormat::Depth32F)
				return true;
			return false;
		}
	}
	// ----------------------


	Texture::Texture(const Image* image, const TextureConfig& config)
	{
		mId = 0;
		mIsImageTexture = true;

		if (!image || !image->IsValid())
		{
			LOG_ERROR("Tried to load an invalid image as texture");
			return;
		}

		if (!Load(image, config))
			LOG_ERROR("Failed to load Texture: %s", image->GetFileName().c_str());
	}

	Texture::Texture(int width, int height, TextureFormat textureFormat, const TextureConfig& config)
	{
		mId = 0;
		mTextureFormat = textureFormat;
		mIsImageTexture = false;
		mWidth = width;
		mHeight = height;

		glGenTextures(1, &mId);
		glBindTexture(GL_TEXTURE_2D, mId);

		glTexImage2D(GL_TEXTURE_2D, 0, ToGlInternalFormat(mTextureFormat), mWidth, mHeight, 0, ToGlFormat(mTextureFormat), ToGlType(mTextureFormat), nullptr);
		GLint glWrap = ToGlTextureWrap(config.wrap);
		GLint glMinFilter = ToGlTextureFilter(config.filter, config.mipmap);
		GLint glMagFilter = ToGlTextureFilter(config.filter);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, glWrap);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, glWrap);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, glMinFilter);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, glMagFilter);
		glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, glm::value_ptr(config.borderColor));

		if (config.compareRefToTexture && IsDepthFormat(textureFormat))
		{
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
		}
		
		if (config.mipmap)
			glGenerateMipmap(GL_TEXTURE_2D);

		glBindTexture(GL_TEXTURE_2D, 0);
	}

	Texture::~Texture()
	{
		if (IsValid())
			glDeleteTextures(1, &mId);
	}

	void Texture::Resize(const glm::vec2& size)
	{
		if (mIsImageTexture)
		{
			LOG_WARN("Can not resize image based textures... Yet!");
			return;
		}

		mWidth = size.x;
		mHeight = size.y;

		glBindTexture(GL_TEXTURE_2D, mId);
		glTexImage2D(GL_TEXTURE_2D, 0, ToGlInternalFormat(mTextureFormat), mWidth, mHeight, 0, ToGlFormat(mTextureFormat), ToGlType(mTextureFormat), nullptr);
		glBindTexture(GL_TEXTURE_2D, 0);
	}

	bool Texture::Load(const Image* image, const TextureConfig& config)
	{
		mWidth = image->GetWidth();
		mHeight= image->GetHeight();
		mNumChannels = image->GetNumChannels();

		if		(mNumChannels == 1) { mTextureFormat = TextureFormat::R8;}
		else if (mNumChannels == 2) { mTextureFormat = TextureFormat::RG8;}
		else if (mNumChannels == 3) { mTextureFormat = TextureFormat::RGB8;}
		else if (mNumChannels == 4) { mTextureFormat = TextureFormat::RGBA8;}
		else
		{
			LOG_ERROR("Unsupported channel count (%d) in image: %s", mNumChannels, image->GetFileName().c_str());
			return false;
		}

		glGenTextures(1, &mId);
		glBindTexture(GL_TEXTURE_2D, mId);

		glTexImage2D(GL_TEXTURE_2D, 0, ToGlInternalFormat(mTextureFormat), mWidth, mHeight, 0, ToGlFormat(mTextureFormat), ToGlType(mTextureFormat), image->GetData());
		GLint glWrap = ToGlTextureWrap(config.wrap);
		GLint glMinFilter = ToGlTextureFilter(config.filter, config.mipmap);
		GLint glMagFilter = ToGlTextureFilter(config.filter);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, glWrap);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, glWrap);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, glMinFilter);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, glMagFilter);
		glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, glm::value_ptr(config.borderColor));
		// Image based texture don't need GL_COMPARE_REF_TO_TEXTURE

		if (config.mipmap)
			glGenerateMipmap(GL_TEXTURE_2D);

		glBindTexture(GL_TEXTURE_2D, 0);

		return true;
	}
	
	void Texture::Bind(int slot) const
	{
		glActiveTexture(GL_TEXTURE0 + slot);
		glBindTexture(GL_TEXTURE_2D, mId);
	}
}