#pragma once

namespace Dawn
{
	// Forward declarations
	class Clip;

	struct CrossFadeTarget
	{
	public:
		Clip* clip = nullptr;
		float time = 0.0f;			// playback time of the clip
		float duration = 0.0f;		// fade duration
		float timeElapsed = 0.0f;	// fade timer

		inline CrossFadeTarget() = default;

		inline CrossFadeTarget(Clip* clip, float time, float duration)
			: clip(clip)
			, time(time)
			, duration(duration)
			, timeElapsed(0.0f)
		{}
	};
}