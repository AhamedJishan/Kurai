#include "Clip.h"

namespace Dawn
{
	Clip::Clip()
	{
		mName = "--UnNamed--";
	}

	unsigned int Clip::GetSize() const
	{
		return mTracks.size();
	}
	
	unsigned int Clip::GetIdAtIndex(unsigned int index) const
	{
		return mTracks[index].GetId();
	}
	
	void Clip::SetIdAtIndex(unsigned int index, unsigned int id)
	{
		mTracks[index].SetId(id);
	}
	
	float Clip::Sample(Pose& outPose, float time, bool looping)
	{
		if (GetDuration() == 0.0f)
			return 0.0f;

		time = AdjustTimeToFitRange(time, looping);

		for (unsigned int i = 0; i < mTracks.size(); i++)
		{
			unsigned int jointId = mTracks[i].GetId();
			Transform local = outPose.GetLocalTransform(jointId);
			Transform animated = mTracks[i].Sample(local, time, looping);
			outPose.SetLocalTransform(jointId, animated);
		}
		return time;
	}
	
	TransformTrack& Clip::operator[](unsigned int joint)
	{
		unsigned int size = mTracks.size();
		for (unsigned int i = 0; i < size; i++)
		{
			if (mTracks[i].GetId() == joint)
				return mTracks[i];
		}

		mTracks.push_back(TransformTrack());
		mTracks[mTracks.size() - 1].SetId(joint);
		return mTracks[mTracks.size() - 1];
	}
	
	void Clip::RecalculateDuration()
	{
		mStartTime = 0.0f;
		mEndTime = 0.0f;
		bool startSet = false;
		bool endSet = false;

		for (unsigned int i = 0; i < mTracks.size(); i++)
		{
			if (mTracks[i].IsValid())
			{
				float startTime = mTracks[i].GetStartTime();
				float endTime = mTracks[i].GetEndTime();

				if (startTime < mStartTime || !startSet)
				{
					mStartTime = startTime;
					startSet = true;
				}
				if (endTime > mEndTime || !endSet)
				{
					mEndTime = endTime;
					endSet = true;
				}
			}
		}
	}

	float Clip::AdjustTimeToFitRange(float inTime, bool looping)
	{
		float duration = mEndTime - mStartTime;
		if (looping)
		{
			if (duration <= 0.0f)
				return 0.0f;

			inTime = fmodf(inTime - mStartTime, duration);
			if (inTime < 0.0f)
				inTime += duration;
			inTime += mStartTime;
		}
		else
		{
			if (inTime <= mStartTime)
				return mStartTime;
			if (inTime >= mEndTime)
				return mEndTime;
		}

		return inTime;
	}
}