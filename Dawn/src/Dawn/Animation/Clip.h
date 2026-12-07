#pragma once

#include <vector>
#include <string>
#include "TransformTrack.h"
#include "Pose.h"

namespace Dawn
{
	class Clip
	{
	public:
		Clip();

		float Sample(Pose& outPose, float time);
		// Mainly used while loading the animation. 
		// Returns the TransformTrack object for a specific joint. 
		// If a track for a specified joint doesn't exist, than it creates a new one.
		TransformTrack& operator[](unsigned int joint);

		unsigned int GetSize() const;
		unsigned int GetIdAtIndex(unsigned int index) const;
		bool GetLooping() const { return mLooping; }
		const std::string& GetName() const { return mName; }
		const std::string& GetAssetPath() const { return mAssetPath; }
		float GetStartTime() const { return mStartTime; }
		float GetEndTime() const { return mEndTime; }
		float GetDuration() const { return mEndTime - mStartTime; }

		void SetIdAtIndex(unsigned int index, unsigned int id);
		void SetLooping(bool isLooping) { mLooping = isLooping; }
		void SetName(const std::string& name) { mName = name; }
		void SetAssetPath(const std::string& assetPath) { mAssetPath = assetPath; }

		// To be called by the code that loads the clip.
		void RecalculateDuration();

	protected:
		float AdjustTimeToFitRange(float inTime);

	protected:
		bool mLooping;
		float mStartTime;
		float mEndTime;

		std::string mName;
		std::string mAssetPath;
		std::vector<TransformTrack> mTracks;
	};
}