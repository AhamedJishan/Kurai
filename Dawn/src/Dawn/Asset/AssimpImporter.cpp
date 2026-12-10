#include "AssimpImporter.h"

#include <vector>
#include <unordered_map>
#include <glm/vec3.hpp>
#include <glm/vec2.hpp>
#include <glm/mat4x4.hpp>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <Dawn/Utils/Log.h>
#include <Dawn/Animation/Skeleton.h>
#include <Dawn/Animation/Clip.h>
#include <Dawn/Rendering/Image.h>
#include "RawModel.h"
#include "RawMesh.h"
#include "RawMaterial.h"

namespace Dawn:: AssimpImporter
{
	namespace
	{
		RawMesh* GetRawMesh(const aiMesh* aiMesh, Skeleton* skeleton);
		RawMaterial* GetRawMaterial(const aiMaterial* aiMat, const aiScene* scene, const std::string& modelPath);
		// key format: "~emb:<ModelPath>:<EmbeddedName>"
		std::string BuildEmbeddedTextureKey(const std::string& modelPath, const std::string& embeddedName);
		Image* GetEmbeddedImage(const aiTexture* texture, const std::string& modelPath);
		Clip* GetAnimationClip(const std::string& assetPath, const aiAnimation* aiAnimation, const Skeleton* skeleton);
		Skeleton* GetSkeleton(const std::string& assetPath, const aiScene* aiScene);
	}


	RawModel* LoadRawModel(const std::string& filename)
	{
		const std::string directory = filename.substr(0, filename.find_last_of("/\\") + 1);

		Assimp::Importer importer;
		importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTS, false);

		const aiScene* scene = importer.ReadFile(filename,
			aiProcess_JoinIdenticalVertices |
			aiProcess_GenSmoothNormals |
			aiProcess_CalcTangentSpace |
			aiProcess_Triangulate |
			aiProcess_LimitBoneWeights);
		if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
		{
			LOG_ERROR("Assimp error: %s", importer.GetErrorString());
			return nullptr;
		}

		RawModel* rawModel = new RawModel();
		rawModel->SetDirectory(directory);

		// Load Skeleton
		Skeleton* skeleton = GetSkeleton(filename, scene);
		if (skeleton)
			rawModel->SetSkeleton(skeleton);

		// Load Animation Clips
		for (unsigned int i = 0; i < scene->mNumAnimations; i++)
			rawModel->AddAnimationClip(GetAnimationClip(filename, scene->mAnimations[i], skeleton));

		// Load Meshes
		for (unsigned int i = 0; i < scene->mNumMeshes; i++)
			rawModel->AddRawMesh(GetRawMesh(scene->mMeshes[i], skeleton));

		// Load Materials
		for (unsigned int i = 0; i < scene->mNumMaterials; i++)
			rawModel->AddRawMaterial(GetRawMaterial(scene->mMaterials[i], scene, filename));
		
		// Load Embedded Textures
		for (unsigned int i = 0; i < scene->mNumTextures; i++)
			rawModel->AddEmbeddedImage(GetEmbeddedImage(scene->mTextures[i], filename));

		return rawModel;
	}


	namespace
	{
		glm::mat4 AssimpToGlm(const aiMatrix4x4& m)
		{
			return glm::mat4(
				m.a1, m.b1, m.c1, m.d1,
				m.a2, m.b2, m.c2, m.d2,
				m.a3, m.b3, m.c3, m.d3,
				m.a4, m.b4, m.c4, m.d4
			);
		}
		glm::vec2 AssimpToGlm(const aiVector2D& v)
		{
			return glm::vec2(v.x, v.y);
		}
		glm::vec3 AssimpToGlm(const aiVector3D& v)
		{
			return glm::vec3(v.x, v.y, v.z);
		}
		glm::quat AssimpToGlm(const aiQuaternion& q)
		{
			return glm::quat(q.w, q.x, q.y, q.z);
		}

		RawMesh* GetRawMesh(const aiMesh* aiMesh, Skeleton* skeleton)
		{
			const std::string name = aiMesh->mName.C_Str();
			int materialIndex = aiMesh->mMaterialIndex;
			std::vector<Vertex> vertices;
			std::vector<unsigned int> indices;
			std::vector<VertexSkinData> skinDatas;

			// --- VERTICES ---
			vertices.reserve(aiMesh->mNumVertices);
			for (unsigned int i = 0; i < aiMesh->mNumVertices; i++)
			{
				Vertex vertex;

				vertex.Position = AssimpToGlm(aiMesh->mVertices[i]);
				vertex.Normal = AssimpToGlm(aiMesh->mNormals[i]);
				vertex.Tangent = AssimpToGlm(aiMesh->mTangents[i]);

				if (aiMesh->HasTextureCoords(0))
				{
					vertex.TexCoord = AssimpToGlm(aiMesh->mTextureCoords[0][i]);
				}

				vertices.emplace_back(vertex);
			}
			// --- INDICES ---
			indices.reserve(aiMesh->mNumFaces * 3);
			for (unsigned int i = 0; i < aiMesh->mNumFaces; i++)
			{
				const aiFace& aiFace = aiMesh->mFaces[i];
				for (unsigned int j = 0; j < aiFace.mNumIndices; j++)
				{
					indices.emplace_back(aiFace.mIndices[j]);
				}
			}
			// --- VERTEX SKIN DATA ---
			unsigned int numBones = aiMesh->mNumBones;
			bool hasSkinData = skeleton && numBones > 0;
			if (hasSkinData)
			{
				hasSkinData = true;
				skinDatas.resize(vertices.size());
				for (unsigned int aiBoneIndex = 0; aiBoneIndex < numBones; aiBoneIndex++)
				{
					const aiBone* bone = aiMesh->mBones[aiBoneIndex];

					std::string jointName = bone->mName.C_Str();
					int jointId = skeleton->GetJointId(jointName);

					unsigned int numWeights = bone->mNumWeights;
					for (unsigned int i = 0; i < numWeights; i++)
					{
						unsigned int vertexId = bone->mWeights[i].mVertexId;
						float weight = static_cast<float>( bone->mWeights[i].mWeight );

						if (vertexId >= vertices.size())
						{
							LOG_ERROR("Mesh '%s' vertexId '%d' is greater than vertex count '%d'", aiMesh->mName, vertexId, vertices.size());
							continue;
						}

						skinDatas[vertexId].AddWeight(jointId, weight);
					}
				}
			}

			return new RawMesh(name, materialIndex, std::move(vertices), std::move(indices), std::move(skinDatas), hasSkinData);
		}

		RawMaterial* GetRawMaterial(const aiMaterial* aiMat, const aiScene* scene, const std::string& modelPath)
		{
			RawMaterial* rawMaterial = new RawMaterial();

			float shininess;
			if (aiMat->Get(AI_MATKEY_SHININESS, shininess) == aiReturn_SUCCESS)
				rawMaterial->SetShininess(shininess);
			aiColor3D diffuseColor;
			if (aiMat->Get(AI_MATKEY_COLOR_DIFFUSE, diffuseColor) == aiReturn_SUCCESS)
				rawMaterial->SetDiffuseColor(glm::vec3(diffuseColor.r, diffuseColor.g, diffuseColor.b));
			aiColor3D specularColor;
			if (aiMat->Get(AI_MATKEY_COLOR_SPECULAR, specularColor) == aiReturn_SUCCESS)
				rawMaterial->SetSpecularColor(glm::vec3(specularColor.r, specularColor.g, specularColor.b));
			aiColor3D emissiveColor;
			if (aiMat->Get(AI_MATKEY_COLOR_EMISSIVE, emissiveColor) == aiReturn_SUCCESS)
				rawMaterial->SetEmissiveColor(glm::vec3(emissiveColor.r, emissiveColor.g, emissiveColor.b));

			aiString scratchPath;
			if (aiMat->GetTexture(aiTextureType_BASE_COLOR, 0, &scratchPath) == aiReturn_SUCCESS)
			{
				if (scene->GetEmbeddedTexture(scratchPath.C_Str()))
					scratchPath = BuildEmbeddedTextureKey(modelPath, scratchPath.C_Str());
				rawMaterial->SetAlbedoTexturePath(scratchPath.C_Str());
			}
			scratchPath.Clear();
			if (aiMat->GetTexture(aiTextureType_DIFFUSE, 0, &scratchPath) == aiReturn_SUCCESS)
			{
				if (scene->GetEmbeddedTexture(scratchPath.C_Str()))
					scratchPath = BuildEmbeddedTextureKey(modelPath, scratchPath.C_Str());
				rawMaterial->SetDiffuseTexturePath(scratchPath.C_Str());
			}
			scratchPath.Clear();
			if (aiMat->GetTexture(aiTextureType_SPECULAR, 0, &scratchPath) == aiReturn_SUCCESS)
			{
				if (scene->GetEmbeddedTexture(scratchPath.C_Str()))
					scratchPath = BuildEmbeddedTextureKey(modelPath, scratchPath.C_Str());
				rawMaterial->SetSpecularTexturePath(scratchPath.C_Str());
			}
			scratchPath.Clear();
			if (aiMat->GetTexture(aiTextureType_NORMALS, 0, &scratchPath) == aiReturn_SUCCESS)
			{
				if (scene->GetEmbeddedTexture(scratchPath.C_Str()))
					scratchPath = BuildEmbeddedTextureKey(modelPath, scratchPath.C_Str());
				rawMaterial->SetNormalTexturePath(scratchPath.C_Str());
			}
			scratchPath.Clear();
			if (aiMat->GetTexture(aiTextureType_HEIGHT, 0, &scratchPath) == aiReturn_SUCCESS)
			{
				if (scene->GetEmbeddedTexture(scratchPath.C_Str()))
					scratchPath = BuildEmbeddedTextureKey(modelPath, scratchPath.C_Str());
				rawMaterial->SetHeightTexturePath(scratchPath.C_Str());
			}
			scratchPath.Clear();
			if (aiMat->GetTexture(aiTextureType_EMISSIVE, 0, &scratchPath) == aiReturn_SUCCESS)
			{
				if (scene->GetEmbeddedTexture(scratchPath.C_Str()))
					scratchPath = BuildEmbeddedTextureKey(modelPath, scratchPath.C_Str());
				rawMaterial->SetEmissiveTexturePath(scratchPath.C_Str());
				// NOTE: Temporary fix
				rawMaterial->SetEmissiveColor(glm::vec3(1));
			}

			return rawMaterial;
		}

		std::string BuildEmbeddedTextureKey(const std::string& modelPath, const std::string& embeddedName)
		{
			return "~emb:" + modelPath + ":" + embeddedName;
		}

		Image* GetEmbeddedImage(const aiTexture* texture, const std::string& modelPath)
		{
			Image* image = nullptr;

			int height = texture->mHeight;
			int width = texture->mWidth;
			std::string name = BuildEmbeddedTextureKey(modelPath, texture->mFilename.C_Str());

			if (height == 0)	// Compressed image
			{
				image = new Image(name, reinterpret_cast<unsigned char*>(texture->pcData), width);
			}
			else				// Un-compressed image
			{
				int rgbaDataSize = width * height * 4;
				std::vector<unsigned char> rgbaData(static_cast<size_t>(rgbaDataSize));	// 4 bytes per texel

				const aiTexel* texels = texture->pcData;
				for (unsigned int i = 0; i < width * height; i++)
				{
					rgbaData[i * 4 + 0] = texels[i].r;
					rgbaData[i * 4 + 1] = texels[i].g;
					rgbaData[i * 4 + 2] = texels[i].b;
					rgbaData[i * 4 + 3] = texels[i].a;
				}

				image = new Image(name, rgbaData.data(), width, height);
			}

			return image;
		}

		Interpolation AssimpToInterpolation(aiAnimInterpolation aiInterpolation)
		{
			Interpolation interpolation;
			switch (aiInterpolation)
			{
			case aiAnimInterpolation_Step:
				interpolation = Interpolation::Constant;
				break;
			case aiAnimInterpolation_Linear:
				interpolation = Interpolation::Linear;
				break;
			default:
				LOG_WARN("Unsupported Assimp interpolation type. Falling back to linear.");
				interpolation = Interpolation::Linear;
				break;
			}

			return interpolation;
		}

		Clip* GetAnimationClip(const std::string& assetPath, const aiAnimation* aiAnimation, const Skeleton* skeleton)
		{
			if (!skeleton)
				return nullptr;

			Clip* clip = new Clip();
			clip->SetAssetPath(assetPath);
			clip->SetName(aiAnimation->mName.C_Str());
			float ticksPerSecond  = static_cast<float>(aiAnimation->mTicksPerSecond);
			ticksPerSecond = (ticksPerSecond == 0.0f) ? 25.0f : ticksPerSecond;

			for (unsigned int channelIndex = 0; channelIndex < aiAnimation->mNumChannels; channelIndex++)
			{
				const aiNodeAnim* track = aiAnimation->mChannels[channelIndex];
				int jointId = skeleton->GetJointId(track->mNodeName.C_Str());

				if (jointId == -1)
					continue;

				TransformTrack& transformTrack = (*clip)[jointId];
				// Position track
				transformTrack.GetPositionTrack().SetSize(track->mNumPositionKeys);
				for (unsigned int i = 0; i < track->mNumPositionKeys; i++)
				{
					float timeInTicks = static_cast<float>(track->mPositionKeys[i].mTime);

					aiAnimInterpolation aiInterpolation = track->mPositionKeys[i].mInterpolation;
					transformTrack.GetPositionTrack().SetInterpolation(AssimpToInterpolation(aiInterpolation));

					aiVector3D aiVec3 = track->mPositionKeys[i].mValue;
					transformTrack.GetPositionTrack()[i].mTime = timeInTicks / ticksPerSecond;
					transformTrack.GetPositionTrack()[i].mValues[0] = aiVec3.x;
					transformTrack.GetPositionTrack()[i].mValues[1] = aiVec3.y;
					transformTrack.GetPositionTrack()[i].mValues[2] = aiVec3.z;
				}
				// Scale track
				transformTrack.GetScaleTrack().SetSize(track->mNumScalingKeys);
				for (unsigned int i = 0; i < track->mNumScalingKeys; i++)
				{
					float timeInTicks = static_cast<float>(track->mScalingKeys[i].mTime);

					aiAnimInterpolation aiInterpolation = track->mScalingKeys[i].mInterpolation;
					transformTrack.GetScaleTrack().SetInterpolation(AssimpToInterpolation(aiInterpolation));

					aiVector3D aiVec3 = track->mScalingKeys[i].mValue;
					transformTrack.GetScaleTrack()[i].mTime = timeInTicks / ticksPerSecond;
					transformTrack.GetScaleTrack()[i].mValues[0] = aiVec3.x;
					transformTrack.GetScaleTrack()[i].mValues[1] = aiVec3.y;
					transformTrack.GetScaleTrack()[i].mValues[2] = aiVec3.z;
				}
				// Rotation track
				transformTrack.GetRotationTrack().SetSize(track->mNumRotationKeys);
				for (unsigned int i = 0; i < track->mNumRotationKeys; i++)
				{
					float timeInTicks = static_cast<float>(track->mRotationKeys[i].mTime);

					aiAnimInterpolation aiInterpolation = track->mRotationKeys[i].mInterpolation;
					transformTrack.GetRotationTrack().SetInterpolation(AssimpToInterpolation(aiInterpolation));

					aiQuaternion aiQuat = track->mRotationKeys[i].mValue;
					transformTrack.GetRotationTrack()[i].mTime = timeInTicks / ticksPerSecond;
					transformTrack.GetRotationTrack()[i].mValues[0] = aiQuat.w;
					transformTrack.GetRotationTrack()[i].mValues[1] = aiQuat.x;
					transformTrack.GetRotationTrack()[i].mValues[2] = aiQuat.y;
					transformTrack.GetRotationTrack()[i].mValues[3] = aiQuat.z;
				}
			}
			clip->RecalculateDuration();

			return clip;
		}

		void ProcessNode(
			const aiNode* node,
			Pose& outPose,
			std::vector<int>& outParents,
			std::vector<std::string>& outJointNames,
			std::vector<glm::mat4>& outInvBindPoseMatrices,
			const std::unordered_map<std::string, glm::mat4>& boneNameToInvBindPoseMap, 
			int parentIndex)
		{
			std::string nodeName = node->mName.C_Str();

			auto it = boneNameToInvBindPoseMap.find(nodeName);
			if (it != boneNameToInvBindPoseMap.end())
			{
				aiVector3D scale;
				aiVector3D position;
				aiQuaternion rotation;
				node->mTransformation.Decompose(scale, rotation, position);

				Transform transform;
				transform.scale = AssimpToGlm(scale);
				transform.position = AssimpToGlm(position);
				transform.rotation = AssimpToGlm(rotation);

				int currentIndex = outPose.AddJoint(transform);
				outParents.push_back(parentIndex);
				outJointNames.push_back(it->first);
				outInvBindPoseMatrices.push_back(it->second);

				parentIndex = currentIndex;
			}

			for (unsigned int i = 0; i < node->mNumChildren; i++)
				ProcessNode(node->mChildren[i], outPose, outParents, outJointNames, outInvBindPoseMatrices, boneNameToInvBindPoseMap, parentIndex);
		}

		Skeleton* GetSkeleton(const std::string& assetPath, const aiScene* aiScene)
		{
			std::unordered_map<std::string, glm::mat4> boneNameToInvBindPoseMap;

			for (unsigned int i = 0; i < aiScene->mNumMeshes; i++)
			{
				for (unsigned int j = 0; j < aiScene->mMeshes[i]->mNumBones; j++)
				{
					aiBone* bone = aiScene->mMeshes[i]->mBones[j];
					std::string boneName = bone->mName.C_Str();
					glm::mat4 invBindPose = AssimpToGlm(bone->mOffsetMatrix);
					boneNameToInvBindPoseMap.emplace(boneName, invBindPose);
				}
			}

			if (boneNameToInvBindPoseMap.size() == 0)
				return nullptr;

			glm::mat4 globalRootNodeInvMat = glm::inverse(AssimpToGlm(aiScene->mRootNode->mTransformation));

			Pose bindPose;
			std::vector<int> parents;
			std::vector<std::string> jointNames;
			std::vector<glm::mat4> invBindPoseMatrices;

			ProcessNode(aiScene->mRootNode, bindPose, parents, jointNames, invBindPoseMatrices, boneNameToInvBindPoseMap, -1);

			Skeleton* skeleton = new Skeleton(assetPath, bindPose, parents, jointNames, invBindPoseMatrices, globalRootNodeInvMat);

			return skeleton;
		}
	}
}