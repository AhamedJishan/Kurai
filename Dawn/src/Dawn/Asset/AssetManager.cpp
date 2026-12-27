#include "AssetManager.h"
#include <Dawn/Utils/Log.h>

#include <memory>
#include <optional>
#include <Dawn/Rendering/Image.h>
#include <Dawn/Rendering/Texture.h>
#include <Dawn/Rendering/Shader.h>
#include <Dawn/Rendering/Mesh.h>
#include <Dawn/Animation/Clip.h>
#include <Dawn/Animation/Skeleton.h>
#include "RawModel.h"
#include "RawMesh.h"
#include "ShaderParser.h"
#include "AssimpImporter.h"


namespace Dawn
{
    AssetManager::AssetManager()
    {
        // Nothing for now
    }

    AssetManager::~AssetManager()
    {
        for (auto& it : mTextures)
            delete it.second;
        mTextures.clear();
        LOG_INFO("Destroyed all Textures");

        for (auto& it : mShaders)
            delete it.second;
        mShaders.clear();
        LOG_INFO("Destroyed all Shaders");

        for (auto& it : mRawModels)
            delete it.second;
        mRawModels.clear();
        LOG_INFO("Destroyed all RawModels");

        for (auto& it : mStaticMeshes)
        {
            for (Mesh* mesh : it.second)
                if (mesh)
                    delete mesh;
        }
        mStaticMeshes.clear();
        for (auto& it : mSkinnedMeshes)
        {
            for (Mesh* mesh : it.second)
                if (mesh)
                    delete mesh;
        }
        mSkinnedMeshes.clear();
        LOG_INFO("Destroyed all Meshes");
    }
    
    Texture* AssetManager::GetTexture(const std::string& filePath)
    {
        auto it = mTextures.find(filePath);
        if (it != mTextures.end())
            return it->second;

        const Image* embeddedImage = nullptr;
        if (filePath.size() >= 5 && filePath.substr(0, 5) == "~emb:")
        {
            size_t lastColonIndex = filePath.find_last_of(':');
            std::string modelPath = filePath.substr(5, lastColonIndex - 5);

            RawModel* model = GetRawModel(modelPath);
            if (model)
                for (const Image* image : model->GetEmbeddedImages())
                    if (image->GetFileName() == filePath)
                        embeddedImage = image;
        }

        Image* imageLoadedFromDisk = nullptr;
        if (!embeddedImage)
        {
            imageLoadedFromDisk = new Image(filePath);
            if (!imageLoadedFromDisk->IsValid())
            {
                delete imageLoadedFromDisk;
                return nullptr;
            }
        }

        Texture* texture = nullptr;
        if (embeddedImage)
            texture = new Texture(embeddedImage);
        else
            texture = new Texture(imageLoadedFromDisk);

        delete imageLoadedFromDisk;

        if (!texture->IsValid())
        {
            delete texture;
            return nullptr;
        }

        LOG_INFO("Loaded Texture: %s", filePath.c_str());
        mTextures.emplace(filePath, texture);

        return texture;
    }

    Shader* AssetManager::GetShader(const std::string& shaderPath, bool skinned, const std::vector<std::string>& defines)
    {
        std::string key = shaderPath;
        if (skinned)
            key += " | SKINNED";

        auto it = mShaders.find(key);
        if (it != mShaders.end())
            return it->second;

        std::vector<std::string> shaderDefines;
        if (skinned) shaderDefines.push_back("SKINNED");
        for (const std::string& define : defines) shaderDefines.push_back(define);

        std::optional<ShaderSources> shaderSources = ParseShader(shaderPath, shaderDefines);
        if (!shaderSources.has_value())
            return nullptr;

        Shader* shader = new Shader(shaderSources->vertex, shaderSources->fragment, shaderSources->geometry);

        if (!shader || !shader->IsValid())
        {
            LOG_ERROR("Invalid shader: '%s'", key.c_str());
            delete shader;
            return nullptr;
        }
            
        mShaders[key] = shader;
        return shader;
    }

    RawModel* AssetManager::GetRawModel(const std::string& path)
    {
        auto it = mRawModels.find(path);
        if (it != mRawModels.end())
            return it->second;

        RawModel* rawModel = AssimpImporter::LoadRawModel(path);
        if (!rawModel)
        {
            delete rawModel;
            return nullptr;
        }

        mRawModels.emplace(path, rawModel);

        return rawModel;
    }

    Skeleton* AssetManager::GetSkeleton(const std::string& path)
    {
        RawModel* rawModel = GetRawModel(path);
        if (!rawModel)
            return nullptr;

        Skeleton* skeleton = rawModel->GetSkeleton();

        if (!skeleton)
            LOG_ERROR("'%s' doesn't have a skeleton", path.c_str());

        return skeleton;
    }

    Clip* AssetManager::GetAnimationClip(const std::string& path)
    {
        const RawModel* rawModel = GetRawModel(path);
        if (!rawModel)
            return nullptr;

        const std::vector<Clip*>& clips = rawModel->GetAnimationClips();

        if (clips.size() == 0)
        {
            LOG_ERROR("'%s' doesn't have any animation clips", path.c_str());
            return nullptr;
        }

        return clips[0];
    }

    const std::vector<Mesh*>& AssetManager::GetMeshes(const std::string& path, bool requestSkinning)
    {
        std::unordered_map<std::string, std::vector<Mesh*>>& meshCache = requestSkinning ? mSkinnedMeshes : mStaticMeshes;

        auto it = meshCache.find(path);
        if (it != meshCache.end())
            return it->second;

        const RawModel* rawModel = GetRawModel(path);
        if (!rawModel)
        {
            // cache an empty result
            meshCache.emplace(path, std::vector<Mesh*>{});
            return meshCache.at(path);
        }

        const std::vector<RawMesh*>& rawMeshes = rawModel->GetRawMeshes();

        std::vector<Mesh*> meshes;
        meshes.reserve(rawMeshes.size());
        for (RawMesh* rawMesh : rawMeshes)
        {
            MeshType meshType = (requestSkinning && rawMesh->HasSkinData()) ? MeshType::Skinned : MeshType::Static;

            meshes.emplace_back(new Mesh(rawMesh, meshType));
        }

        meshCache.emplace(path, std::move(meshes));

        return meshCache.at(path);
    }
}