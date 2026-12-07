// #pragma once

// namespace ECSEngine {

// template <typename... Components>
// class MovementSystem : public System<Components...> {
// public:
//     const std::string& GetName() const override {
//         static std::string name("MovementSystem");
//         return name;
//     }

//     tSystemReturn Run(EngineView<Components...>* engine) override { return kContinue; }
// };

// }  // namespace ECSEngine

#pragma once
#include "scene.h"

namespace ECSEngine {

template <typename... Components>
class MovementSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("MovementSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override { 
        (void)(engine);
        auto& entityManager = scene->GetEntityManager();
        for (const Entity& entity: entityManager){
            if (entityManager.IsValid(entity.GetID()) && entityManager.template HasComponent<LocationComponent>(entity.GetID()) &&entityManager.template HasComponent<MovementComponent>(entity.GetID())){
                LocationComponent& location = entityManager.template GetComponent<LocationComponent>(entity.GetID());
                MovementComponent& movement = entityManager.template GetComponent<MovementComponent>(entity.GetID());
                location.loc.x += movement.velocity.x;
                location.loc.y += movement.velocity.y;
                
                // set sprite scale to face movement direction
                // if (entityManager.template HasComponent<SpriteComponent>(entity.GetID())) {
                //     SpriteComponent& sc = entityManager.template GetComponent<SpriteComponent>(entity.GetID());
                //     if (movement.velocity.x < 0) {
                //         sc.scale.x *= sc.scale.x < 0 ? 1 : -1;
                //     } else {
                //         sc.scale.x *= sc.scale.x > 0 ? 1 : -1;
                //     }
                // }
            }
        }
        return kContinue;
    }
};

}  // namespace ECSEngine

