#pragma once

#include <vector>
#include <string>
#include <glm/mat4x4.hpp>
#include "Pose.h"

namespace Dawn
{
	class Skeleton
	{
	public:
		Skeleton(const std::string& assetPath,
				const Pose& bindPose, 
				const std::vector<int>& parents,
				const std::vector<std::string>& jointNames,
				const std::vector<glm::mat4>& invBindPoseMatrices,
				const glm::mat4& globalRootInvMat);

		const std::string& GetAssetPath() const { return mAssetPath; }
		const Pose& GetBindPose() const;
		int GetNumBones() const { return mJointNames.size(); }
		int GetParent(unsigned int index) const;
		const std::vector<int>& GetParents() const;
		int GetJointId(const std::string& jointName) const;
		const std::string& GetJointName(unsigned int index) const;
		const std::vector<std::string>& GetJointNames() const;
		const std::vector<glm::mat4>& GetInvBindPoseMatrices() const;
		const glm::mat4& GetRootGlobalInvMatrix() const { return mGlobalRootInvMat; }
		void GetBindPoseMatrices(std::vector<glm::mat4>& outBindPoseMatrices) const;
		bool IsAncestorDescendant(int ancestorJoint, int descendantJoint) const;

	protected:
		std::string mAssetPath;
		Pose mBindPose;
		std::vector<int> mParents;
		std::vector<std::string> mJointNames;
		std::vector<glm::mat4> mInvBindPoseMatrices;
		glm::mat4 mGlobalRootInvMat;
	};
}