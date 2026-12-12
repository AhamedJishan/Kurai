#include "CrossFadeTest.h"

#include <Dawn/Core/Actor.h>
#include <Dawn/Input/Input.h>

namespace Kurai
{
	CrossFadeTest::CrossFadeTest(Dawn::Actor* owner)
		:Component(owner)
	{
	}

	std::vector<Dawn::Property> CrossFadeTest::GetProperties()
	{
		return 
		{
			{"OneShot Clip", &mOneShotClip, Dawn::PropertyType::String}
		};
	}
	
	void CrossFadeTest::Update(float deltaTime)
	{
		if (!mAnimator)
			mAnimator = GetOwner()->GetComponent<Dawn::Animator>();

		if (!mAnimator)
			return;

		if (Dawn::Input::GetKeyDown(Dawn::Key::Space))
		{
			mAnimator->PlayOneShot(mOneShotClip);
		}
	}
}