#pragma once

#include "Component.h"
#include "SystemManager.h"
#include "InputComponent.h"
#include "ControllerComponent.h"
#include "Keyboard.h"
#include "AnimationSystem.h"
#include "SpriteManager.h"
#include "CollisionComponent.h"
#include <functional>

namespace ECSEngine {

template <typename ...Components>
class ControllerSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name = "ControllerSystem";
        return name;
    }
    using LevelLoader = std::function<void(EngineView<Components...>&,SceneView<Components...>*,int)>; //created with help from chatGPT for switching levels
    LevelLoader loadLevel;

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& eManager = scene->GetEntityManager();
        auto& sManager = engine->GetSpriteManager();
        ComponentStorage<GameControllerComponent>& gControllers = eManager.template GetComponentStorage<GameControllerComponent>();
        for (size_t i = 0; i < gControllers.mStorage.size(); i++) {
            if (!gControllers.mValid[i]) {
                continue;
            }
            GameControllerComponent& c = gControllers.mStorage[i];
            InputComponent& input = eManager.template GetComponent<InputComponent>(c.entity);

            if (input.keydown.test(Key::P)) {
                input.keydown.reset(Key::P);
                auto newscene = engine->MakeScene();
                if (scene->isTitle){       
                    loadLevel(*engine, newscene.get(), 1);
                }else{
                    CreatePauseScene(engine, newscene.get(), c.gResourcePath);

                }
                engine->AddScene(newscene);
            }
            if (scene->isTitle){
                return kContinue;
            }

            if (c.objective == std::numeric_limits<EntityID>::max()) {
                c.objective = eManager.CreateEntity("goal");
                LocationComponent loc{{100, 100}};
                if (c.level == 1){
                    loc.loc = {169.f, -1152.f};
                }else if (c.level == 2){
                    loc.loc = {600.f, -1220.f};
                }else if (c.level == 3){
                    loc.loc = {169.f, -1300.f};
                } else if (c.level == 4) {
                    loc.loc = {169.f, -2100.f};
                } else if (c.level == 5) {
                    loc.loc = {468.f, -2480.f};
                }
                eManager.template AddComponent<LocationComponent>(c.objective, loc);
                SpriteComponent sprite;
                sprite.textureID = sManager.RegisterTexture(c.gResourcePath + "tileset.png", Rect{{180, 164}, 16, 16});
                sprite.bounds = Rect{{0, 0}, 64, 64};
                sprite.worldSpace = true;
                sprite.scale = {4, 4};
                sprite.shader = "goal";
                eManager.template AddComponent<SpriteComponent>(c.objective, sprite);
                CollisionComponent hitbox;
                hitbox.collisionBox = Rect{{0, 0}, 32, 32};
                hitbox.doesDamage = 0;
                hitbox.staticEntity = 0;
                eManager.template AddComponent<CollisionComponent>(c.objective, hitbox);
            } else if (!eManager.IsValid(c.objective)) {
                if (c.level < 5 && loadLevel){
                    c.level++;
                    auto newscene = engine->MakeScene();
                    loadLevel(*engine, newscene.get(), c.level);
                    engine->AddScene(newscene);
                }else{
                    for (int l = c.level; l > 0; l--) {
                        engine->PopScene();
                    }
                }
                

                return kContinue;
            }
        }
        return kContinue;
    }
    void CreateTitleScene(EngineView<Components...>* engine, SceneView<Components...>* scene, std::string resources){
        scene->isTitle = true;
        scene->GetShaderManager().RegisterShader(resources + "default.frag", "main");
        scene->GetShaderManager().RegisterShader(resources + "rain.frag", "rain");
        auto& eManager = scene->GetEntityManager();
        EntityID background = eManager.CreateEntity("background");
        SpriteID bgTexture = engine->GetSpriteManager().RegisterTexture(resources+"MainTitleScreen.png", {{0.f,0.f}, 1024.f, 768.f});
        eManager.template AddComponent<LocationComponent>(background, {{0.f, 0.f}});
        eManager.template AddComponent<SpriteComponent>(background,{bgTexture, {{0.f, 0.f}, 1024.f, 768.f},false, 0, "rain", {1.f, 1.f}});

        EntityID frog = eManager.CreateEntity("titleFrog");
        eManager.template AddComponent<LocationComponent>(frog, {{500.f, 75.f}});
        SpriteID frogTexture = engine->GetSpriteManager().RegisterTexture(resources + "frog_spritesheets/frog_green_spritesheet.png", {{64.f, 288.f}, 32.f, 32.f});

        SpriteID sideEye0 = engine->GetSpriteManager().RegisterTexture(resources + "frog_spritesheets/frog_green_spritesheet.png",Rect{{64.f, 288.f}, 32.f, 32.f});

        SpriteID sideEye1 = engine->GetSpriteManager().RegisterTexture(resources + "frog_spritesheets/frog_green_spritesheet.png",Rect{{96.f, 288.f}, 32.f, 32.f});

        Animation pSideEye = {sideEye0, sideEye0, sideEye0, sideEye0,sideEye0, sideEye0, sideEye0, sideEye0,sideEye0, sideEye0, sideEye0, sideEye0,sideEye0, sideEye1, sideEye1, sideEye1,sideEye1, sideEye1, sideEye1, sideEye1};

        engine->GetSpriteManager().RegisterAnimation("sideEye", pSideEye);
        eManager.template AddComponent<SpriteComponent>(frog, {frogTexture, {{0.f, 0.f}, 32.f, 32.f}, false, 2, "main", {12.f, 12.f}});
        eManager.template AddComponent<AnimationComponent>(frog, {0, "sideEye", true, false, 5, 5});

        EntityID controller = eManager.CreateEntity("controller");

        eManager.template AddComponent<InputComponent>(controller, {controller});

        eManager.template AddComponent<GameControllerComponent>(controller, {controller, resources});
        auto controllerSystem =std::make_unique<ControllerSystem<Components...>>();
        controllerSystem->loadLevel = loadLevel;
        scene->GetSystemManager().AddSystem(std::move(controllerSystem));

        scene->GetSystemManager().AddSystem(std::make_unique<SpriteSystem<Components...>>());
        scene->GetSystemManager().AddSystem(std::make_unique<AnimationSystem<Components...>>());
    }

private:
    void CreatePauseScene(EngineView<Components...>* engine, SceneView<Components...>* scene, std::string resources) {
        scene->isPaused = true;
        scene->GetShaderManager().RegisterShader(resources + "default.frag", "main");
        scene->GetShaderManager().RegisterShader(resources + "pause_background.frag", "pause_background");
        auto& eManager = scene->GetEntityManager();

        EntityID pauseText = eManager.CreateEntity("pausedText");
        SpriteID pauseTexture = engine->GetSpriteManager().RegisterTexture(resources + "paused_text.png", {{296.f, 376.f}, 1328.f, 272.f});
        eManager.template AddComponent<LocationComponent>(pauseText, {{50.f, 200.f}});
        eManager.template AddComponent<SpriteComponent>(pauseText, {pauseTexture, {{0.f, 0.f}, 256.f, 64.f}, false, 2, "main", {0.25f, 0.25f}});

        EntityID frog = eManager.CreateEntity("pausedFrog");
        eManager.template AddComponent<LocationComponent>(frog, {{500.f, 75.f}});
        SpriteID frogTexture = engine->GetSpriteManager().RegisterTexture(resources + "frog_spritesheets/frog_green_spritesheet.png", {{0.f, 0.f}, 32.f, 32.f});
        eManager.template AddComponent<SpriteComponent>(frog, {frogTexture, {{0.f, 0.f}, 32.f, 32.f}, false, 2, "main", {12.f, 12.f}});
        eManager.template AddComponent<AnimationComponent>(frog, {0, "idle", true, false, 5, 5});

        EntityID background = eManager.CreateEntity("pauseBackground");

        SpriteID bgTexture = engine->GetSpriteManager().RegisterTexture(resources + "forest_far.png",{{0.f, 0.f}, 1.f, 1.f});
        eManager.template AddComponent<LocationComponent>(background, {{0.f, 0.f}});
        eManager.template AddComponent<SpriteComponent>(background,{bgTexture,{{0.f, 0.f}, 1024.f, 768.f},false,0,"pause_background", {1024.f, 768.f}});

        EntityID instructions = eManager.CreateEntity("instructions");
        SpriteID instructionTexture = engine->GetSpriteManager().RegisterTexture(resources+"paused_instructions.png", {{0.f,0.f}, 1024.f, 768.f});
        eManager.template AddComponent<LocationComponent>(instructions, {{0.f, 0.f}});
        eManager.template AddComponent<SpriteComponent>(instructions,{instructionTexture, {{0.f, 0.f}, 1024.f, 768.f},false, 0, "main", {1.f, 1.f}});

        scene->GetSystemManager().AddSystem(std::make_unique<AnimationSystem<Components...>>());
        scene->GetSystemManager().AddSystem(std::make_unique<SpriteSystem<Components...>>());
    }
};

}