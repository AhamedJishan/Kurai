#pragma once

#include <string>
#include <vector>

namespace Dawn
{
	// Forward declarations
	class RawMesh;
	class RawMaterial;
	class Skeleton;
	class Clip;
	class Image;

	class RawModel
	{
	public:
		RawModel() = default;
		~RawModel()
		{
			if (mSkeleton)
				delete mSkeleton;
			for (Clip* clip : mClips)
				delete clip;
			for (RawMesh* rawMesh : mRawMeshes)
				delete rawMesh;
			for (RawMaterial* rawMaterial : mRawMaterials)
				delete rawMaterial;
			for (Image* image : mEmbeddedImages)
				delete image;
		}

		Skeleton* GetSkeleton() const { return mSkeleton; }
		const std::string& GetDirectory() const { return mDirectory; }
		const std::vector<Clip*>& GetAnimationClips() const { return mClips; }
		const std::vector<RawMesh*>& GetRawMeshes() const { return mRawMeshes; }
		const std::vector<RawMaterial*>& GetRawMaterials() const { return mRawMaterials; }
		const std::vector<Image*>& GetEmbeddedImages() const { return mEmbeddedImages; }

		void SetSkeleton(Skeleton* skeleton) { mSkeleton = skeleton; }
		void SetDirectory(const std::string& directory) { mDirectory = directory; }
		void AddAnimationClip(Clip* clip) { mClips.push_back(clip); }
		void AddRawMesh(RawMesh* rawMesh) { mRawMeshes.push_back(rawMesh); }
		void AddRawMaterial(RawMaterial* rawMaterial) { mRawMaterials.push_back(rawMaterial); }
		void AddEmbeddedImage(Image* image) { mEmbeddedImages.push_back(image); }

		RawModel(const RawModel&) = delete;
		RawModel& operator=(const RawModel&) = delete;

	private:
		std::string mDirectory;

		Skeleton* mSkeleton;
		std::vector<Clip*> mClips;
		std::vector<RawMesh*> mRawMeshes;
		std::vector<RawMaterial*> mRawMaterials;
		std::vector<Image*> mEmbeddedImages;
	};
}