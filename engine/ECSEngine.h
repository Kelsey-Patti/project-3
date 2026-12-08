// #pragma once

// #include <vector>

// #include "CameraComponent.h"
// #include "CollisionComponent.h"
// #include "EntityManager.h"
// #include "InputComponent.h"
// #include "LocationComponent.h"
// #include "MathUtil.h"
// #include "ScoreComponent.h"
// #include "SoundManager.h"
// #include "SpawnComponent.h"
// #include "SpriteComponent.h"
// #include "SpriteManager.h"
// #include "SystemManager.h"
// #include "WindowManager.h"
// #include <SFML/Graphics.hpp>
// #include <SFML/Window.hpp>

// namespace ECSEngine {

// template <typename... Components>
// class EngineView {
// public:
//     virtual SoundManager& GetSoundManager() = 0;
//     virtual SpriteManager& GetSpriteManager() = 0;
//     virtual EntityManager<Components...>& GetEntityManager() = 0;
//     virtual WindowManager& GetWindowManager() = 0;
// };

// template <typename... Components>
// class ECSEngine : public EngineView<Components...> {
// public:
//     ECSEngine(unsigned int width, unsigned int height, const std::string& name);
//     ~ECSEngine();

//     void Run();

//     SoundManager& GetSoundManager() override { return mSoundManager; }

//     SpriteManager& GetSpriteManager() override { return mSpriteManager; }

//     EntityManager<Components...>& GetEntityManager() override { return mEntityManager; }

//     WindowManager& GetWindowManager() override { return mWindowManager; }

//     SystemManager<Components...>& GetSystemManager() { return mSystemManager; }

// private:
//     bool ProcessEvents();
//     void DebugDraw();

//     EntityManager<Components...> mEntityManager;
//     SystemManager<Components...> mSystemManager;
//     SpriteManager mSpriteManager;
//     SoundManager mSoundManager;
//     WindowManager mWindowManager;

//     // For debugging - pause and step the engine
//     bool running, step;
//     int debug;
// };

// template <typename... Components>
// ECSEngine<Components...>::ECSEngine(unsigned int width, unsigned int height,
//                                     const std::string& name)
//     : mWindowManager(width, height, name) {}

// template <typename... Components>
// ECSEngine<Components...>::~ECSEngine() {}

// template <typename... Components>
// void ECSEngine<Components...>::Run() {}

// template <typename... Components>
// bool ECSEngine<Components...>::ProcessEvents() {
//     return true;
// }

// template <typename... Components>
// void ECSEngine<Components...>::DebugDraw() {}

// }  // namespace ECSEngine

#pragma once

#include <vector>

#include "CameraComponent.h"
#include "CollisionComponent.h"
#include "EntityManager.h"
#include "Keyboard.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "ScoreComponent.h"
#include "SoundManager.h"
#include "SpawnComponent.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include "scene.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>

namespace ECSEngine {

template <typename... Components>
class EngineView {
public:
    virtual SoundManager& GetSoundManager() = 0;
    virtual SpriteManager& GetSpriteManager() = 0;
    virtual WindowManager& GetWindowManager() = 0;
    virtual std::shared_ptr<SceneView<Components...>> GetScene() = 0;
    virtual std::shared_ptr<SceneView<Components...>> MakeScene() = 0;
    virtual void AddScene(std::shared_ptr<SceneView<Components...>> scene) = 0;
    virtual void PopScene() = 0;
};

template <typename... Components>
class ECSEngine : public EngineView<Components...> {
public:
    ECSEngine(unsigned int width, unsigned int height, const std::string& name);
    ~ECSEngine();

    void Run();

    SoundManager& GetSoundManager() override { return mSoundManager; }

    SpriteManager& GetSpriteManager() override { return mSpriteManager; }

    WindowManager& GetWindowManager() override { return mWindowManager; }

    std::shared_ptr<SceneView<Components...>> GetScene() override
	{
		return mScenes.back();
	}
	std::shared_ptr<SceneView<Components...>> MakeScene() override
	{
		auto ptr = new ECSScene<Components...>(mWindowManager);
		return std::shared_ptr<ECSScene<Components...>>(ptr);
	}
	void AddScene(std::shared_ptr<SceneView<Components...>> scene) override
	{
		mNewScenes.push_back(scene);
	}
	void PopScene()
	{
		mScenes.pop_back();
	}


private:
    bool ProcessEvents();
    void DebugDraw();
    void PressKey(unsigned int k);
    void ReleaseKey(unsigned int k);

    std::vector<std::shared_ptr<SceneView<Components...>>> mScenes;
std::vector<std::shared_ptr<SceneView<Components...>>> mNewScenes;
    SpriteManager mSpriteManager;
    SoundManager mSoundManager;
    WindowManager mWindowManager;

    // For debugging - pause and step the engine
    bool running = true; 
    bool step = false;
    int debug = 0;
};

template <typename... Components>
ECSEngine<Components...>::ECSEngine(unsigned int width, unsigned int height,
                                    const std::string& name)
    : mWindowManager(width, height, name) {}

template <typename... Components>
ECSEngine<Components...>::~ECSEngine() {}

template <typename... Components>
void ECSEngine<Components...>::Run() {
    while (mWindowManager.GetWindow()->isOpen()) {

        for (auto& scene : mNewScenes) {
            mScenes.push_back(scene);
        }
        mNewScenes.clear();
        if (mScenes.empty()) {
            return;
        }
        
        ProcessEvents();

        if (!mWindowManager.GetWindow()->isOpen()) {
            return;
        }

        mWindowManager.GetWindow()->clear();
        
        auto scene = GetScene();
        if (scene->DoOneFrame(this) == kSceneDone) {
            if (!mScenes.empty() && GetScene() == scene) {
                PopScene();
            }
        }

        if (debug && !mScenes.empty() && GetScene() == scene) {
            DebugDraw();
        }
        mWindowManager.GetWindow()->display();
    }
}

template <typename... Components>
bool ECSEngine<Components...>::ProcessEvents() {
    while (const std::optional event = mWindowManager.GetWindow()->pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            mWindowManager.GetWindow()->close();
        } else if (event->is<sf::Event::Resized>()) {
            
        } else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
            sf::Keyboard::Scan key = keyPressed->scancode;
            if (key == sf::Keyboard::Scan::Escape) {
                debug = !debug;
                PressKey(Key::Escape);
            } else if (key == sf::Keyboard::Scan::D) {
                PressKey(Key::Right);
            } else if (key == sf::Keyboard::Scan::A) {
                PressKey(Key::Left);
            } else if (key == sf::Keyboard::Scan::W) {
                PressKey(Key::Up);
            } else if (key == sf::Keyboard::Scan::S) {
                PressKey(Key::Down);
            } else if (key == sf::Keyboard::Scan::Z) {
                PressKey(Key::Z);
            } else if (key == sf::Keyboard::Scan::C) {
                PressKey(Key::C);
            } else if (key == sf::Keyboard::Scan::P) {
                PressKey(Key::P);
            }
        } else if (const auto* keyReleased = event->getIf<sf::Event::KeyReleased>()) {
            sf::Keyboard::Scan key = keyReleased->scancode;
            if (key == sf::Keyboard::Scan::Escape) {
                ReleaseKey(Key::Escape);
            } else if (key == sf::Keyboard::Scan::D) {
                ReleaseKey(Key::Right);
            } else if (key == sf::Keyboard::Scan::A) {
                ReleaseKey(Key::Left);
            } else if (key == sf::Keyboard::Scan::W) {
                ReleaseKey(Key::Up);
            } else if (key == sf::Keyboard::Scan::S) {
                ReleaseKey(Key::Down);
            } else if (key == sf::Keyboard::Scan::Z) {
                ReleaseKey(Key::Z);
            } else if (key == sf::Keyboard::Scan::C) {
                ReleaseKey(Key::C);
            } else if (key == sf::Keyboard::Scan::P) {
                ReleaseKey(Key::P);
            }
        }
    }
    return true;
}

template <typename... Components>
void ECSEngine<Components...>::DebugDraw() {
    //mWindowManager.DebugFrameRect(mWindowManager.GetWindowBounds(), 255, 0, 0);
    if (mScenes.empty()) {
        return;
    }

    auto& entityManager = GetScene()->GetEntityManager();
    auto& windowManager = GetScene()->GetWindowManager();
    for (Entity e : entityManager.mEntities) {
        if (entityManager.IsValid(e.GetID()) && entityManager.template HasComponent<CollisionComponent>(e.GetID())) {
            CollisionComponent c = entityManager.template GetComponent<CollisionComponent>(e.GetID());
            LocationComponent l = entityManager.template GetComponent<LocationComponent>(e.GetID());

            windowManager.DebugFrameRect(c.collisionBox + l.loc, 255, 0, 0);
        }
    }

    // sf::Sprite texAtlas(mSpriteManager.GetTexture());
    // texAtlas.setScale({0.5, 0.5});
    // windowManager.GetWindow()->draw(texAtlas);
}

template <typename... Components>
void ECSEngine<Components...>::PressKey(unsigned int k) {
    if (mScenes.empty()) {
        return;
    }

    auto& entityManager = GetScene()->GetEntityManager();

    ComponentStorage<InputComponent>& storage =
        entityManager.template GetComponentStorage<InputComponent>();

    for (size_t i = 0; i < storage.mStorage.size(); i++) {
        if (!storage.mValid[i]) {
            continue;
        }
        storage.mStorage[i].keydown.set(k, true);
    }
}

template <typename... Components>
void ECSEngine<Components...>::ReleaseKey(unsigned int k) {
    if (mScenes.empty()) {
        return;
    }

    auto& entityManager = GetScene()->GetEntityManager();

    ComponentStorage<InputComponent>& storage =
        entityManager.template GetComponentStorage<InputComponent>();
    for (size_t i = 0; i < storage.mStorage.size(); i++) {
        if (!storage.mValid[i]) {
            continue;
        }
        storage.mStorage[i].keydown.set(k, false);
    }
}

}  // namespace ECSEngine
