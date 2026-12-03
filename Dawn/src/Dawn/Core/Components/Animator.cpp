#include "Animator.h"

#include <Dawn/Asset/Assets.h>
#include <Dawn/Animation/Skeleton.h>
#include <Dawn/Animation/Clip.h>
#include <Dawn/Utils/Log.h>

namespace Dawn
{
	std::vector<Property> Animator::GetProperties()
	{
		return 
		{
			{"Skeleton", &mSkeletonAssetPath, PropertyType::String},
			{"Clips", &mClipNameToPathCache, PropertyType::StringPairList},
			{"ActiveClip", &mActiveClipName, PropertyType::String}
		};
	}

	void Animator::OnPropertiesChanged()
	{
		SetSkeleton(mSkeletonAssetPath);

		mClips.clear();
		for (auto& [clipName, clipAssetPath] : mClipNameToPathCache)
			if (!clipName.empty() && !clipAssetPath.empty())
				AddClip(clipName, Assets::GetAnimationClip(clipAssetPath));

		if (!mActiveClipName.empty())
			Play(mActiveClipName);
	}

	Animator::Animator(Actor* owner)
		:Component(owner)
	{
	}
	
	Animator::~Animator()
	{
	}

	void Animator::Update(float deltaTime)
	{
		if (mSkeleton == nullptr)
			return;

		mAnimatedPose = mSkeleton->GetBindPose();	// giving bind pose as default pose

		if (!mActiveClipName.empty())
			if (auto it = mClips.find(mActiveClipName); it != mClips.end())
				it->second->Sample(mAnimatedPose, mPlaybackTime);

		BuildGlobalTransforms(mAnimatedPose, mGlobalTransforms);

		const glm::mat4& rootGlobalInvMatrix = mSkeleton->GetRootGlobalInvMatrix();
		const std::vector<glm::mat4>& invBindPoseMatrices = mSkeleton->GetInvBindPoseMatrices();

		mMatrixPalette.resize(mGlobalTransforms.size(), glm::mat4(1.0f));
		for (size_t i = 0; i < mGlobalTransforms.size(); i++)
			mMatrixPalette[i] = rootGlobalInvMatrix * mGlobalTransforms[i] * invBindPoseMatrices[i];

		mPlaybackTime += deltaTime;
	}

	void Animator::Play(const std::string& clipName)
	{
		auto it = mClips.find(clipName);
		if (it == mClips.end())
		{
			LOG_ERROR("Couldn't find a clip named '%s'", clipName.c_str());
			mActiveClipName = "";
			return;
		}

		if (clipName == mActiveClipName)
			return;

		mPlaybackTime = 0.0f;
		mActiveClipName = clipName;
	}

	void Animator::SetSkeleton(const std::string& skeletonAssetPath)
	{
		if (skeletonAssetPath.empty())
		{
			mSkeleton = nullptr;
			return;
		}

		Skeleton* skeleton = Assets::GetSkeleton(skeletonAssetPath);
		if (!skeleton)
		{
			mSkeletonAssetPath = "";
			mSkeleton = nullptr;
			return;
		}
		mSkeleton = skeleton; 
		mSkeletonAssetPath = skeletonAssetPath;
		mMatrixPalette.assign(mSkeleton->GetNumBones(), mSkeleton->GetRootGlobalInvMatrix());
	}

	void Animator::AddClip(const std::string& clipName, Clip* clip)
	{
		if (!clip)
		{
			LOG_ERROR("Clip '%s' is an invalid clip", clipName.c_str());
			return;
		}
		mClips.emplace(clipName, clip);
	}

	void Animator::BuildGlobalTransforms(const Pose& pose, std::vector<glm::mat4>& outGlobalTransforms)
	{
		if (!mSkeleton)
			return;

		pose.GetLocalTransformMatrices(mLocalTransforms);
		outGlobalTransforms.resize(mLocalTransforms.size());

		for (size_t i = 0; i < outGlobalTransforms.size(); i++)
		{
			int parentId = mSkeleton->GetParent(i);

			if (parentId == -1)
				outGlobalTransforms[i] = mLocalTransforms[i];
			else
				outGlobalTransforms[i] = outGlobalTransforms[parentId] * mLocalTransforms[i];
		}
	}

	void Animator::Blend(Pose& outPose, const Pose& a, const Pose& b, float t, int rootJoint)
	{
		for (int i = 0; i < (int)outPose.GetSize(); i++)
		{
			if (rootJoint >= 0)
				if (!mSkeleton->IsAncestorDescendant(rootJoint, i))
					continue;

			outPose.SetLocalTransform(i, Transform::Mix(a.GetLocalTransform(i), b.GetLocalTransform(i), t));
		}
	}
}