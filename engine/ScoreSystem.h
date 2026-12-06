// #pragma once

// namespace ECSEngine {

// template <typename... Components>
// class ScoreSystem : public System<Components...> {
// public:
//     const std::string& GetName() const override {
//         static std::string name("ScoreSystem");
//         return name;
//     }

//     tSystemReturn Run(EngineView<Components...>* engine) override { return kContinue; }
// };

// }  // namespace ECSEngine

#pragma once
#include "scene.h"
namespace ECSEngine {

template <typename... Components>
class ScoreSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("ScoreSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override { 
        (void)(engine);
        auto& entityManager = scene->GetEntityManager();
        ComponentStorage<ScoreComponent>& sc = entityManager.template GetComponentStorage<ScoreComponent>();
        for (size_t idx = 0; idx < sc.mStorage.size(); idx++){
            if (sc.mValid[idx]) {
                ScoreComponent& score = sc.mStorage[idx];

                int scoreNumber = score.score;
                int firstDigit = scoreNumber/100;
                int secondDigit = (scoreNumber/10)%10;
                int thirdDigit = (scoreNumber)%10;
                int digits[3] = {firstDigit, secondDigit, thirdDigit};
                for (int i = 0; i<3; i++){
                    EntityID entityID = score.digitID[i];
                    if (entityManager.IsValid(entityID)&&entityManager.template HasComponent<SpriteComponent>(entityID)){
                        SpriteComponent& sprite = entityManager.template GetComponent<SpriteComponent>(entityID);
                        sprite.textureID = score.digitTextureID[digits[i]];
                    }
               }
               break;
            }
        }
        return kContinue; 
    }
};

}  // namespace ECSEngine
