#pragma once

#include <string>

namespace Dawn
{
	/// Owns raw image data.
	/// Loads pixels on construction and frees them automatically on destruction.
	/// IsValid() reports whether loading succeeded.
	class Image
	{
	public:
		// Load from disk
		Image(const std::string& filePath, bool flipVertically = true, int desiredChannels = 0);
		// Load compressed image from memory
		Image(const std::string& fileName, const unsigned char* data, int dataSize, bool flipVertically = true, int desiredChannels = 0);
		// Load Uncompressed image from memory. Assumes each texel is 4 bytes RGBA
		Image(const std::string& fileName, const unsigned char* data, int width, int height);
		~Image();

		// Delete copy and move
		Image(const Image&) = delete;
		Image& operator=(const Image&) = delete;

		bool IsValid() const { return mData != nullptr; }
		unsigned char* GetData() const { return mData; }

		const std::string& GetFileName() const { return mFileName; }

		int GetWidth() const { return mWidth; }
		int GetHeight() const { return mHeight; }
		int GetNumChannels() const { return mNumChannels; }

	private:
		unsigned char* mData = nullptr;
		std::string mFileName;

		int mWidth = 0;
		int mHeight = 0;
		int mNumChannels = 0;

		bool mStbiData = false;
	};
}