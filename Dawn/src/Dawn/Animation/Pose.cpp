#include "Pose.h"

namespace Dawn
{
	Pose::Pose()
	{}

	Pose::Pose(const Pose& pose)
	{
		*this = pose;
	}

	Pose::Pose(unsigned int numJoints)
	{
		SetSize(numJoints);
	}

	int Pose::AddJoint(const Transform& localTransform)
	{
		mJoints.push_back(localTransform);
		return mJoints.size() - 1;
	}

	unsigned int Pose::GetSize()
	{
		return mJoints.size();
	}

	void Pose::SetSize(unsigned int size)
	{
		mJoints.resize(size);
	}

	void Pose::GetLocalTransformMatrices(std::vector<glm::mat4>& outLocalTransformMatrices) const
	{
		outLocalTransformMatrices.resize(mJoints.size());

		for (unsigned int i = 0; i < mJoints.size(); i++)
			outLocalTransformMatrices[i] = mJoints[i].ToMatrix();
	}

	const Transform& Pose::GetLocalTransform(unsigned int index) const
	{
		return mJoints[index];
	}

	void Pose::SetLocalTransform(unsigned int index, const Transform& transform)
	{
		mJoints[index] = transform;
	}

	Pose& Pose::operator=(const Pose & pose)
	{
		if (this == &pose)
			return *this;

		if (mJoints.size() != pose.mJoints.size())
			mJoints.resize(pose.mJoints.size());
		
		if (mJoints.size() != 0)
			mJoints = pose.mJoints;

		return *this;
	}

	bool Pose::operator==(const Pose& other)
	{
		if (mJoints.size() != other.mJoints.size())
			return false;

		unsigned int size = mJoints.size();
		for (unsigned int i = 0; i < size; i++)
		{
			Transform thisLocal = mJoints[i];
			Transform otherLocal = other.mJoints[i];

			if (thisLocal.position != otherLocal.position)
				return false;
			if (thisLocal.rotation != otherLocal.rotation)
				return false;
			if (thisLocal.scale != otherLocal.scale)
				return false;
		}
		return true;
	}

	bool Pose::operator!=(const Pose& other)
	{
		return !(*this == other);
	}
}