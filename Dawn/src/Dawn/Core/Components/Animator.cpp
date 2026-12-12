#include "Animator.h"

#include <Dawn/Utils/Log.h>
#include <Dawn/Asset/Assets.h>
#include <Dawn/Animation/Skeleton.h>
#include <Dawn/Animation/Clip.h>
#include <Dawn/Animation/CrossFadeTarget.h>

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
		if (mSkeleton == nullptr || mActiveClipName.empty())
			return;

		// Update mCrossFadeTargets
		for (auto it = mCrossFadeTargets.end(); it != mCrossFadeTargets.begin();)
		{
			it--;
			if (it->timeElapsed >= it->duration)
			{
				mActiveClipName = it->clipName;
				mPlaybackTime = it->time;
				mCrossFadeTargets.erase(mCrossFadeTargets.begin(), it + 1);
				break;
			}
		}

		mAnimatedPose = mSkeleton->GetBindPose();	// giving bind pose as default pose

		// Sample active clip
		if (auto it = mClips.find(mActiveClipName); it != mClips.end())
			mPlaybackTime = it->second->Sample(mAnimatedPose, mPlaybackTime + deltaTime, true);

		// Cross Fade
		for (unsigned int i = 0; i < mCrossFadeTargets.size(); i++)
		{
			CrossFadeTarget& target = mCrossFadeTargets[i];

			mScratchPose = mSkeleton->GetBindPose();
			if (auto it = mClips.find(target.clipName); it != mClips.end())
				target.time = it->second->Sample(mScratchPose, target.time + deltaTime, true);
			else
				LOG_ERROR("Invalid Cross Fade Target clip '%s'", target.clipName.c_str());

			target.timeElapsed += deltaTime;
			float t = target.timeElapsed / target.duration;
			t = glm::clamp(t, 0.0f, 1.0f);
			Blend(mAnimatedPose, mAnimatedPose, mScratchPose, t);
		}

		// One Shot
		if (mOneShot.active)
		{
			if (auto it = mClips.find(mOneShot.name); it != mClips.end())
			{
				mScratchPose = mSkeleton->GetBindPose();
				mOneShot.time = it->second->Sample(mScratchPose, mOneShot.time + deltaTime, false);
				if (mOneShot.time >= it->second->GetEndTime())
					mOneShot.active = false;

				float localT = mOneShot.time - it->second->GetStartTime();
				float duration = it->second->GetDuration();

				float wIn = mOneShot.fadeIn > 0.0f ? glm::clamp(localT / mOneShot.fadeIn, 0.0f, 1.0f) : 1.0f;
				float wOut = mOneShot.fadeOut > 0.0f ? glm::clamp((duration - localT) / mOneShot.fadeOut, 0.0f, 1.0f) : 1.0f;

				Blend(mAnimatedPose, mAnimatedPose, mScratchPose, glm::min(wIn, wOut));
			}
			else
				mOneShot.active = false;
		}

		BuildGlobalTransforms(mAnimatedPose, mGlobalTransforms);

		mMatrixPalette.resize(mGlobalTransforms.size(), glm::mat4(1.0f));
		for (size_t i = 0; i < mGlobalTransforms.size(); i++)
			mMatrixPalette[i] = mSkeleton->GetRootGlobalInvMatrix() * mGlobalTransforms[i] * mSkeleton->GetInvBindPoseMatrices()[i];
	}

	void Animator::Play(const std::string& clipName, float fadeDuration)
	{
		if (clipName == mActiveClipName && mCrossFadeTargets.empty())
			return;

		auto it = mClips.find(clipName);
		if (it == mClips.end())
		{
			LOG_ERROR("Couldn't find a clip named '%s'", clipName.c_str());
			return;
		}

		if (fadeDuration <= 0.0f || mActiveClipName.empty())	// No crossfade
		{
			mPlaybackTime = it->second->GetStartTime();
			mActiveClipName = clipName;
			mCrossFadeTargets.clear();
		}
		else													// CrossFade
		{
			if ((mCrossFadeTargets.size() >= 1) && (clipName == mCrossFadeTargets.back().clipName))
				return;

			mCrossFadeTargets.emplace_back(clipName, it->second->GetStartTime(), fadeDuration);
		}
	}

	void Animator::PlayOneShot(const std::string& clipName, float fadeIn, float fadeOut)
	{
		auto it = mClips.find(clipName);
		if (it == mClips.end())
		{
			LOG_ERROR("Couldn't find a clip named '%s'", clipName.c_str());
			return;
		}

		mOneShot = { clipName, it->second->GetStartTime(), fadeIn, fadeOut, true};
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