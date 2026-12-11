#pragma once
#include <Dawn/Core/Component.h>

#include <string>
#include <Dawn/Core/Components/Animator.h>

namespace Kurai
{
	class CrossFadeTest : public Dawn::Component 
	{
	public:
		CrossFadeTest(Dawn::Actor* owner);

		std::vector<Dawn::Property> GetProperties() override;

		void Update(float deltaTime) override;

	private:
		std::string mClipA;
		std::string mClipB;

		Dawn::Animator* mAnimator = nullptr;
	};
}