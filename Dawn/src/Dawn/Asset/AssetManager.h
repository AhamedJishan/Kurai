#pragma once

#include <unordered_map>
#include <string>
#include <vector>

namespace Dawn
{
	// Forward declarations
	class Texture;
	class Shader;
	class RawModel;
	class Mesh;
	class Skeleton;
	class Clip;

	class AssetManager
	{
	public:
		AssetManager();
		~AssetManager();

		Texture* GetTexture(const std::string& filePath);
		Shader* GetShader(const std::string& shaderPath, bool skinned, const std::vector<std::string>& defines);
		RawModel* GetRawModel(const std::string& path);
		Skeleton* GetSkeleton(const std::string& path);
		Clip* GetAnimationClip(const std::string& path);
		const std::vector<Mesh*>& GetMeshes(const std::string& path, bool requestSkinning);

	private:
		Shader* CreateShaderByName(const std::string& name, bool skinned);

	private:
		std::unordered_map<std::string, Texture*> mTextures;
		std::unordered_map<std::string, Shader*> mShaders;
		std::unordered_map<std::string, RawModel*> mRawModels;
		std::unordered_map<std::string, std::vector<Mesh*>> mStaticMeshes;
		// Cache of meshes created for skinned requests. 
		// Individual meshes may still be static if the corresponding RawMesh has no skin data.
		std::unordered_map<std::string, std::vector<Mesh*>> mSkinnedMeshes;
	};
}