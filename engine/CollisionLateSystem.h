// #pragma once

// namespace ECSEngine {

// template <typename... Components>
// class CollisionLateSystem : public System<Components...> {
// public:
//     const std::string& GetName() const override {
//         static std::string name("CollisionLateSystem");
//         return name;
//     }

//     tSystemReturn Run(EngineView<Components...>* engine) override { return kContinue; }
// };

// }  // namespace ECSEngine

#pragma once

#include "scene.h"

namespace ECSEngine {

template <typename... Components>
class CollisionLateSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("CollisionLateSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        (void)(engine);
        auto& eManager = scene->GetEntityManager();
		for (auto e = eManager.begin(); e != eManager.end(); e++) {
            if (!eManager.IsValid(e->GetID()) || !eManager.template HasComponent<CollisionComponent>(e->GetID())) {
				continue;
			}
            CollisionComponent& c = eManager.template GetComponent<CollisionComponent>(e->GetID());
            c.previousCollisionBox = c.collisionBox;
            auto& location = eManager.template GetComponent<LocationComponent>(e->GetID());
            c.previousCollisionBox.topLeft = c.previousCollisionBox.topLeft + location.loc;

            if (c.staticEntity) {
                continue;
            }
            c.prevOnCeiling = c.onCeiling;
            c.prevOnGround = c.onGround;
            c.prevOnLeftWall = c.onLeftWall;
            c.prevOnRightWall = c.onRightWall;
        }

        return kContinue;
    }
};

}  // namespace ECSEngine
