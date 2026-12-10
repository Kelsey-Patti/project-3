#pragma once
#include "EntityManager.h"
#include "WindowManager.h"
#include "SystemManager.h"
#include "ShaderManager.h"

namespace ECSEngine {
enum tSceneReturn {
	kSceneContinue, kSceneDone
};

template <typename... Components>
class SceneView {
	
public:
	// The EntityManager, SystemManager, WindowManager and
	// ShaderManager are owned by the scene.
	// References returned by the following getters remain valid
	// for the lifetime of the scene and should not be retained
	// after the scene is destroyed.
	virtual EntityManager<Components...> &GetEntityManager() = 0;
	virtual WindowManager &GetWindowManager() = 0;
	virtual SystemManager<Components...> &GetSystemManager() = 0;
	virtual tSceneReturn DoOneFrame(EngineView<Components...> *engine) = 0;
	virtual ShaderManager& GetShaderManager() = 0;
	virtual int GetFrame() = 0;
	bool isPaused = false;
	bool isTitle = false;
};

template <typename... Components>
class ECSScene : public SceneView<Components...>
{
public:
	EntityManager<Components...> &GetEntityManager() override{
		return mEntityManager;
	}
	WindowManager &GetWindowManager() override{
		return mWindowManager;
	}
	SystemManager<Components...> &GetSystemManager() override{
		return mSystemManager;
	}
	[[nodiscard]] tSceneReturn DoOneFrame(EngineView<Components...> *engine) override{
		if (mSystemManager.Run(engine, this) == kExit)
			return kSceneDone;
		++frame;
		return kSceneContinue;
	}
	ShaderManager& GetShaderManager() override {
		return mShaderManager;
	}
	int GetFrame() override {
		return frame;
	}
private:
	template <typename... T>
	friend class ECSEngine;
	ECSScene(WindowManager &windowManager)
	:mWindowManager(windowManager.GetWindow())
	{}
	EntityManager<Components...> mEntityManager;
	SystemManager<Components...> mSystemManager;
	WindowManager mWindowManager;
	ShaderManager mShaderManager;
	int frame = 0;
};
}//namespace ECSEngine