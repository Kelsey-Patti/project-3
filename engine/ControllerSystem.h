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
        return "ControllerSystem";
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        ComponentStorage<GameControllerComponent>& gControllers = scene->GetEntityManager().GetComponentStorage<GameControllerComponent>();
        for (int i = 0; i < gControllers.mStorage.size(); i++) {
            if (!gControllers.mValid[i]) {
                continue;
            }
            GameControllerComponent& c = gControllers.mStorage[i];
            InputComponent& i = scene->GetEntityManager().GetComponent<InputComponent>(c.entity);

            if (input.keydown.test(Key::P)) {
                auto scene = engine->MakeScene();
                CreatePauseScene(engine, )
            }
        }
    }

private:
    void CreatePauseScene(EngineView<Components...>* engine, SceneView<Components...>* scene) {
        scene->GetShaderManager().RegisterShader(gResourcePath + "default.frag", "main");
        auto& eManager = scene->GetEntityManager();
        EntityID pauseText = eManager.CreateEntity("pausedText");
        SpriteID pauseTexture = engine.GetSpriteManager().RegisterTexture(gResourcePath + "paused_text.png", {{296.f, 376.f}, 1328.f, 272.f});
        eManager.AddComponent<LocationComponent>(pauseText, {{512.f, 384.f}});
        eManager.AddComponent<SpriteComponent>(pauseText, {pauseTexture, {{0.f, 0.f}, 256.f, 64.f}, false, 2, "main", {0.25f, 0.25f}});

        EntityID resume = eManager.CreateEntity("resumeButton");
        SpriteID resumeTexture = engine.GetSpriteManager().RegisterTexture(gResourcePath + "resume_button.png", {{0.f, 0.f}, 256.f, 64.f});
        eManager.AddComponent<LocationComponent>(resume, {{512.f, 384.f}});
        eManager.AddComponent<SpriteComponent>(resume, {resumeTexture, {{0.f, 0.f}, 256.f, 64.f}, false, 2, "main"});
        eManager.AddComponent<InputComponent>(resume, {resume});

        scene->GetSystemManager().AddSystem(std::make_unique<SpriteSystem<Components...>>());
    }
}

}