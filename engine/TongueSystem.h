#pragma once

#include <cmath>
#include <algorithm>
#include <SFML/Graphics.hpp>
#include "TongueComponent.h"
#include "LocationComponent.h"
#include "CollisionComponent.h"
#include "SpriteComponent.h"
namespace ECSEngine {

template <typename... Components>
class TongueSystem : public System<Components...> {
public:
    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override{
        (void)(engine);
        auto& entityManager = scene->GetEntityManager();
        auto& windowManager = scene->GetWindowManager();
        auto window = windowManager.GetWindow();

        for (Entity& entity :entityManager.mEntities){
            EntityID id = entity.GetID();
            if (!entityManager.IsValid(id)){
                continue;
            }
            if (!entityManager.template HasComponent<TongueComponent>(id) || !entityManager.template HasComponent<LocationComponent>(id)){
                continue;
            }

            LocationComponent& location = entityManager.template GetComponent<LocationComponent>(id);
            TongueComponent& tongue = entityManager.template GetComponent<TongueComponent>(id);
        

        Point2D mouth = location.loc + Point2D{64.f, 100.f}; 

        if (tongue.state == TongueState::Idle && sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
            auto mousePos = sf::Mouse::getPosition(*window);
            Point2D target = windowManager.WindowToWorld(Point2D{static_cast<float>(mousePos.x), static_cast<float>(mousePos.y)});
            Point2D diff = target - mouth;
            if (Length(diff) > 0.f) {
                tongue.tongueDirection = Normalize(diff);
                tongue.tongueLength = 0.f;
                tongue.state = TongueState::Extending;
            }
        }

        if (tongue.state == TongueState::Extending) {
            float oldLength = tongue.tongueLength;
            tongue.tongueLength = std::min(tongue.tongueLength + tongue.extensionSpeed, tongue.maxLength);

            if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
                auto mousePos = sf::Mouse::getPosition(*window);
                Point2D target = windowManager.WindowToWorld(Point2D{static_cast<float>(mousePos.x), static_cast<float>(mousePos.y)});
                Point2D diff = target - mouth;
                if (Length(diff) > 0.f) {
                    tongue.tongueDirection = Normalize(diff);
                }
            }
            
            for (float i=oldLength; i<=tongue.tongueLength;i += 1.f){
                Point2D checkPoint = mouth + i * tongue.tongueDirection;
                for (Entity& tile : entityManager.mEntities){
                    EntityID tileID = tile.GetID();
                    if (tileID == id || !entityManager.IsValid(tileID)){
                        continue;
                    }
                    if (!entityManager.template HasComponent<CollisionComponent>(tileID) || !entityManager.template HasComponent<LocationComponent>(tileID)){
                        continue;
                    }
                    CollisionComponent& tileCollision = entityManager.template GetComponent<CollisionComponent>(tileID);
                    if (!tileCollision.staticEntity){
                        continue;
                    }

                    LocationComponent& tileLocation = entityManager.template GetComponent<LocationComponent>(tileID);
                    Rect tileRect = tileCollision.collisionBox + tileLocation.loc;

                    if (PointInRect(checkPoint, tileRect)) {
                        tongue.anchorPoint = checkPoint;
                        tongue.tongueLength = i;
                        tongue.restLength = i;
                        tongue.state = TongueState::Attached;
                        break;
                    }
                }
                if (tongue.state == TongueState::Attached) {
                    break;
                }
            }
            if (tongue.state == TongueState::Extending && tongue.tongueLength >= tongue.maxLength) {
                tongue.state = TongueState::Retracting;
            }

        } else if (tongue.state == TongueState::Retracting) {
            tongue.tongueLength -= tongue.retractionSpeed;
            if (tongue.tongueLength <= 0.f) {
                tongue.tongueLength = 0.f;
                tongue.state = TongueState::Idle;
            }
        }
        else if (tongue.state == TongueState::Attached) {
            Point2D diff = tongue.anchorPoint - mouth;

            tongue.tongueLength = Length(diff);
            tongue.tongueDirection = Normalize(diff);

            if (!sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
                tongue.state = TongueState::Retracting;
                SpriteComponent& sprite =entityManager.template GetComponent<SpriteComponent>(id);
                sprite.drawOffset.y = 0.f;

            } else {

                MovementComponent& movement = entityManager.template GetComponent<MovementComponent>(id);

                // Shorten the maximum allowed tongue length
                tongue.restLength = std::max(
                    tongue.minLength,
                    tongue.restLength - tongue.reelSpeed
                );

                if (tongue.tongueLength > tongue.restLength) {

                    float excess = std::min(tongue.tongueLength - tongue.restLength, 10.f);

                CollisionComponent& collision =
                    entityManager.template GetComponent<CollisionComponent>(id);

                Point2D pull = excess * tongue.tongueDirection;

                // Prevent pulling through surfaces
                if ((collision.onCeiling) && pull.y < 0.f) {
                    tongue.state = TongueState::Retracting;
                    movement.velocity.y = 0.f;
                    continue;
                }

                if (collision.onGround && pull.y > 0.f) {
                    pull.y = 0.f;
                }

                if (collision.onLeftWall && pull.x < 0.f) {
                    pull.x = 0.f;
                }

                if (collision.onRightWall && pull.x > 0.f) {
                    pull.x = 0.f;
                }

                // Maintain pulling speed along the surface
                if (Length(pull) > 0.f) {
                    pull = excess * Normalize(pull);
                }

                // Move the frog
                location.loc = location.loc + pull;
                if (Length(pull) > 0.f && entityManager.template HasComponent<AnimationComponent>(id) &&!collision.onGround) {
                    // AnimationComponent& anim = entityManager.template GetComponent<AnimationComponent>(id);
                    // std::string animationWanted;
                    // if (pull.x > 0.4f) {
                    //     animationWanted = "pullR";
                    // } else if (pull.x < -0.4f) {
                    //     animationWanted = "pullL";
                    // } else {
                    //     animationWanted = "pullN";
                    // }
                    // if (anim.anim != animationWanted) {
                    //     anim.PlayAnimation(animationWanted, true);
                    //     SpriteComponent& sprite =entityManager.template GetComponent<SpriteComponent>(id);
                    //     sprite.drawOffset.y = 32.f;
                    // }
                    // Calculate velocity toward the anchor
                    float radialVelocity =movement.velocity.x * tongue.tongueDirection.x + movement.velocity.y * tongue.tongueDirection.y;

                    // Remove velocity away from the anchor
                    if (radialVelocity < 0.f) {
                        movement.velocity = movement.velocity -radialVelocity * tongue.tongueDirection;
                    }
                }
                }
            }
        }
        
        }
        return kContinue;
    }
    const std::string& GetName() const override {
            static std::string name("TongueSystem");
            return name;
        }

    bool PointInRect(Point2D point, const Rect& rect) {
        return point.x >= rect.topLeft.x && point.x <= rect.topLeft.x + rect.width && point.y >= rect.topLeft.y && point.y <= rect.topLeft.y + rect.height;
    }
};

} // namespace ECSEngine