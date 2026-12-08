#pragma once

#include "Component.h"
#include "SystemManager.h"
#include "InputComponent.h"
#include "ControllerComponent.h"
#include "Keyboard.h"

namespace ECSEngine {

template <typename ...Components>
class ControllerSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name = "ControllerSystem";
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        ComponentStorage<GameControllerComponent>& gControllers = scene->GetEntityManager().template GetComponentStorage<GameControllerComponent>();
        for (size_t i = 0; i < gControllers.mStorage.size(); i++) {
            if (!gControllers.mValid[i]) {
                continue;
            }
            GameControllerComponent& c = gControllers.mStorage[i];
            InputComponent& input = scene->GetEntityManager().template GetComponent<InputComponent>(c.entity);

            if (input.keydown.test(Key::P)) {
                auto newscene = engine->MakeScene();
                CreatePauseScene(engine, newscene.get(), c.gResourcePath);
                engine->AddScene(newscene);
            }
        }
        return kContinue;
    }

private:
    void CreatePauseScene(EngineView<Components...>* engine, SceneView<Components...>* scene, std::string resources) {
        auto& eManager = scene->GetEntityManager();
        EntityID pauseText = eManager.CreateEntity("pausedText");
        SpriteID pauseTexture = engine->GetSpriteManager().RegisterTexture(resources + "forest_far.png", {{296.f, 376.f}, 1328.f, 272.f});
        eManager.template AddComponent<LocationComponent>(pauseText, {{512.f, 384.f}});
        eManager.template AddComponent<SpriteComponent>(pauseText, {pauseTexture, {{0.f, 0.f}, 256.f, 64.f}, false, 2, "main", {0.25f, 0.25f}});

        EntityID resume = eManager.CreateEntity("resumeButton");
        SpriteID resumeTexture = engine->GetSpriteManager().RegisterTexture(resources + "resume_button.png", {{0.f, 0.f}, 256.f, 64.f});
        eManager.template AddComponent<LocationComponent>(resume, {{512.f, 384.f}});
        eManager.template AddComponent<SpriteComponent>(resume, {resumeTexture, {{0.f, 0.f}, 256.f, 64.f}, false, 2, "main"});
        eManager.template AddComponent<InputComponent>(resume, {resume});

        scene->GetSystemManager().AddSystem(std::make_unique<SpriteSystem<Components...>>());
    }
};

}