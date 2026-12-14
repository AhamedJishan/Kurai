#pragma once

#include <vector>
#include <string>
#include "EnvironmentSettings.h"

namespace Dawn
{
	// Forward Declarations;
	class Actor;
	class Camera;
	class Application;

	class Scene
	{
	public:
		Scene();
		~Scene();

		void Update(float deltaTime, bool simulate);

		const std::vector<Actor*>& GetActors() const { return mActors; }

		Actor* CreateActor(const std::string& name = "Actor");
		void DestroyActor(Actor* actor);

		EnvironmentSettings& GetEnvironmentSettings() { return mEnvironmentSettings; }
		const EnvironmentSettings& GetEnvironmentSettings() const { return mEnvironmentSettings; }

		void SetMainCamera(Camera* camera);
		Camera* GetMainCamera() const { return mMainCamera; }

		void MarkDirty(bool dirty = true) { mIsDirty = dirty; }
		void ClearDirty() { mIsDirty = false; }
		bool IsDirty() { return mIsDirty; }

		static std::string GetExtension() { return ".scene"; }

	private:
		void DeleteActor(Actor* actor);

	private:
		bool mIsDirty = false;
		bool mUpdatingActors = false;

		Camera* mMainCamera = nullptr;

		std::vector<Actor*> mActors;
		std::vector<Actor*> mPendingActors;

		EnvironmentSettings mEnvironmentSettings;
	};
}