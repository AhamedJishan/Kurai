#pragma once

#include <string>

namespace Dawn
{
	struct CrossFadeTarget
	{
	public:
		std::string clipName = "";
		float time = 0.0f;			// playback time of the clip
		float duration = 0.0f;		// fade duration
		float timeElapsed = 0.0f;	// fade timer

		inline CrossFadeTarget() = default;

		inline CrossFadeTarget(const std::string& clipName, float time, float duration)
			: clipName(clipName)
			, time(time)
			, duration(duration)
			, timeElapsed(0.0f)
		{}
	};
}