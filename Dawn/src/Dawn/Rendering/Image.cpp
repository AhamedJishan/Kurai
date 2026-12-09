#include "Image.h"
#include "Dawn/Utils/Log.h"

#include <stb/stb_image.h>

namespace Dawn
{
	Image::Image(const std::string& filePath, bool flipVertically, int desiredChannels)
		:mFileName(filePath)
		,mStbiData(true)
	{
		stbi_set_flip_vertically_on_load(flipVertically);
		mData = stbi_load(mFileName.c_str(), &mWidth, &mHeight, &mNumChannels, desiredChannels);
		if (mData == nullptr)
			LOG_ERROR("Failed to load image: %s", mFileName.c_str());
	}

	Image::Image(const std::string& fileName, const unsigned char* data, int dataSize, bool flipVertically, int desiredChannels)
		:mFileName(fileName)
		,mStbiData(true)
	{
		stbi_set_flip_vertically_on_load(flipVertically);
		mData = stbi_load_from_memory(data, dataSize, &mWidth, &mHeight, &mNumChannels, desiredChannels);
		if (mData == nullptr)
			LOG_ERROR("Failed to load image: %s", mFileName.c_str());
	}

	Image::Image(const std::string& fileName, const unsigned char* data, int width, int height)
		:mFileName(fileName)
		,mStbiData(false)
		,mWidth(width)
		,mHeight(height)
		,mNumChannels(4)
	{
		if (!data || width <= 0 || height <= 0)
		{
			LOG_ERROR("Invalid raw image data: %s", fileName.c_str());
			return;
		}

		const size_t totalBytes = static_cast<size_t>(mWidth) * static_cast<size_t>(mHeight) * 4;
		mData = new unsigned char[totalBytes];
		std::memcpy(mData, data, totalBytes);
	}

	Image::~Image()
	{
		if (mData)
		{
			if (mStbiData)
				stbi_image_free(mData);
			else
				delete[] mData;
		}
	}
}