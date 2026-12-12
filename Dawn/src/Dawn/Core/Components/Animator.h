#pragma once

#include <Dawn/Core/Component.h>

#include <unordered_map>
#include <vector>
#include <string>
#include <glm/mat4x4.hpp>

#include <Dawn/Animation/Pose.h>

namespace Dawn
{
	// Forward declarations
	class Skeleton;
	class Clip;
	struct CrossFadeTarget;

	class Animator : public Component
	{
	public:
		Animator(Actor* owner);
		~Animator();

		void Update(float deltaTime) override;

		void Play(const std::string& clipName, float fadeDuration = 0.0f);
		void PlayOneShot(const std::string& clipName, float fadeIn = 0.1f, float fadeOut = 0.1f);

		void SetSkeleton(const std::string& skeletonAssetPath);
		void AddClip(const std::string& clipName, Clip* clip);

		const std::vector<glm::mat4>& GetMatrixPalette() const { return mMatrixPalette; }
		const std::string& GetActiveClip() const { return mActiveClipName; }

		std::vector<Property> GetProperties() override;
		void OnPropertiesChanged() override;

	private:
		void BuildGlobalTransforms(const Pose& pose, std::vector<glm::mat4>& outGlobalTransforms);
		void Blend(Pose& outPose, const Pose& a, const Pose& b, float t, int rootJoint = -1);

	private:
		std::string mSkeletonAssetPath;
		const Skeleton* mSkeleton = nullptr;

		float mPlaybackTime = 0.0f;
		std::string mActiveClipName;
		std::unordered_map<std::string, Clip*> mClips;
		std::vector<std::pair<std::string, std::string>> mClipNameToPathCache;

		std::vector<glm::mat4> mMatrixPalette;
		std::vector<CrossFadeTarget> mCrossFadeTargets;

		Pose mAnimatedPose;
		Pose mScratchPose;
		std::vector<glm::mat4> mLocalTransforms;
		std::vector<glm::mat4> mGlobalTransforms;

		struct OneShotClip
		{
			std::string name;
			float time = 0.0f;
			float fadeIn = 0.1f;	// in seconds
			float fadeOut = 0.1f;	// in seconds
			bool active = false;
		} mOneShot;
	};
}