// #pragma once

// #include <unordered_map>

// #include "LocationComponent.h"
// #include "MathUtil.h"
// #include "SpriteComponent.h"
// #include "SystemManager.h"
// #include <SFML/Graphics/Sprite.hpp>
// #include <SFML/Graphics/Texture.hpp>

// namespace ECSEngine {

// template <typename... Components>
// class CameraSystem : public System<Components...> {
// public:
//     const std::string& GetName() const override {
//         static std::string name = "CameraSystem";
//         return name;
//     }

//     tSystemReturn Run(EngineView<Components...>* engine) override { return kContinue; }
// };

// }  // namespace ECSEngine

#pragma once

#include <unordered_map>
#include "CameraComponent.h"
#include "Entity.h"
#include "EntityManager.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "SpriteComponent.h"
#include "SystemManager.h"
#include "CollisionComponent.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include "scene.h"

namespace ECSEngine {

template <typename... Components>
class CameraSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name = "CameraSystem";
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override { 
        (void)(engine);
        auto& entityManager = scene->GetEntityManager();
        auto& windowManager = scene->GetWindowManager();
        for (const Entity& entity: entityManager){
            if (entityManager.IsValid(entity.GetID())&&entityManager.template HasComponent<CameraFollower>(entity.GetID())&&entityManager.template HasComponent<CameraComponent>(entity.GetID())){
                CameraFollower& follower = entityManager.template GetComponent<CameraFollower>(entity.GetID());
                CameraComponent& camera = entityManager.template GetComponent<CameraComponent>(entity.GetID());
                windowManager.SetWorldScale(camera.worldUnitsPerPixel);
                if (entityManager.IsValid(follower.entityID) && entityManager.template HasComponent<LocationComponent>(follower.entityID)){
                    LocationComponent& location = entityManager.template GetComponent<LocationComponent>(follower.entityID);
                    CollisionComponent& collision = entityManager.template GetComponent<CollisionComponent>(follower.entityID);
                    CameraShake& shake = entityManager.template GetComponent<CameraShake>(follower.entityID);
                    Point2D centerOffset(collision.collisionBox.width/2.f, collision.collisionBox.height/2.f);
                    Point2D pos = windowManager.WorldToWindow(location.loc+centerOffset);

                    // float hardLeft = camera.hardExclusion.topLeft.x;
                    // float hardRight = hardLeft + camera.hardExclusion.width;
                    // float softLeft = camera.softExclusion.topLeft.x;
                    // float softRight = softLeft + camera.softExclusion.width;

                    // float cameraChange = 0;
                    // if (pos.x < hardLeft){
                    //     cameraChange = pos.x-hardLeft;
                    // }else if(pos.x <softLeft){
                    //     cameraChange = camera.speed* (pos.x-softLeft);
                    // }else if(pos.x >hardRight){
                    //     cameraChange = pos.x-hardRight;
                    // }else if(pos.x > softRight){
                    //     cameraChange = camera.speed*(pos.x-softRight);
                    // }

                    // camera.position = camera.position + Point2D(cameraChange*camera.worldUnitsPerPixel, 0.f);
                    float hardTop = camera.hardExclusion.topLeft.y;
                    float hardBottom = hardTop + camera.hardExclusion.height;

                    float softTop = camera.softExclusion.topLeft.y;
                    float softBottom = softTop + camera.softExclusion.height;

                    float cameraChange = 0;

                    if (pos.y < hardTop) {
                        cameraChange = pos.y - hardTop;
                    } else if (pos.y < softTop) {
                        cameraChange = camera.speed * (pos.y - softTop);
                    } else if (pos.y > hardBottom) {
                        cameraChange = pos.y - hardBottom;
                    } else if (pos.y > softBottom) {
                        cameraChange = camera.speed * (pos.y - softBottom);
                    }

                    camera.position = camera.position +
                        Point2D(0.f, cameraChange * camera.worldUnitsPerPixel);
                    windowManager.SetWorldCenter(camera.position + shake.offset);

                    shake.offset = 0.75 * shake.offset;
                    if (abs(shake.offset.x) < 2) {
                        shake.offset.x = 0;
                    }
                    if (abs(shake.offset.y) < 2) {
                        shake.offset.y = 0;
                    }
                    break;
                }
            }
        }
        return kContinue;

    }
};

}  // namespace ECSEngine
