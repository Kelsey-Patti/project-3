// #pragma once

// #include "Keyboard.h"

// namespace ECSEngine {

// const float kMaxRunVelocity = 15;
// const float kDashVelocity = 50;
// const float kJumpVelocity = 25;
// const float kGroundRunAcceleration = 5;
// const float kAirRunAcceleration = 4;
// const float kDashInterval = 25;

// template <typename... Components>
// class InputSystem : public System<Components...> {
// public:
//     const std::string& GetName() const override {
//         static std::string name("InputSystem");
//         return name;
//     }

//     tSystemReturn Run(EngineView<Components...>* engine) override { return kContinue; }
// };

// }  // namespace ECSEngine

#pragma once
#include "scene.h"
#include "Keyboard.h"
#include <algorithm>
#include "TongueComponent.h"

namespace ECSEngine {

const float kMaxRunVelocity = 10;
const float kDashVelocity = 20;
const int kDashDuration = 10;
const float kJumpVelocity = 25;
const float kGroundRunAcceleration = 5;
const float kAirRunAcceleration = 4;
const int kDashInterval = 60;
const float kWallFallingSpeed = 2;
const float kDownFallingAcceleration = 12;

template <typename... Components>
class InputSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("InputSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& entityManager = scene->GetEntityManager();
        for (const Entity& entity: entityManager){
            if (!entityManager.IsValid(entity.GetID())) {
                continue;
            }
            if (entityManager.template HasComponent<InputComponent>(entity.GetID())) {
                InputComponent& input = entityManager.template GetComponent<InputComponent>(entity.GetID());
                if (entityManager.template HasComponent<AnimationComponent>(entity.GetID())) {
                    AnimationComponent& playerAnims = entityManager.template GetComponent<AnimationComponent>(entity.GetID());
                    
                    EntityID player = input.entity;

                    if (entityManager.IsValid(player)&&entityManager.template HasComponent<MovementComponent>(player)&&entityManager.template HasComponent<CollisionComponent>(player)){
                        MovementComponent& movement = entityManager.template GetComponent<MovementComponent>(player);

                        if (entityManager.template HasComponent<TongueComponent>(player)) {

                            TongueComponent& tongue =
                                entityManager.template GetComponent<TongueComponent>(player);

                            if (tongue.state == TongueState::Attached) {
                                input.lastKeydown = input.keydown;
                                continue;
                            }
                        }
                        CollisionComponent& collisionPlayer = entityManager.template GetComponent<CollisionComponent>(player);
                        float acceleration;

                        if (collisionPlayer.onGround){
                            acceleration = kGroundRunAcceleration;
                        }else{
                            acceleration = kAirRunAcceleration;
                        }

                        //horizontal movement
                        if (input.keydown.test(Key::Right)){
                            if (movement.velocity.x + acceleration <= kMaxRunVelocity) {
                                movement.velocity.x += acceleration;
                            }
                            if (collisionPlayer.onGround && playerAnims.anim != "walkR") {
                                playerAnims.PlayAnimation("walkR");
                            } else if (!collisionPlayer.onGround && playerAnims.doneAnim && playerAnims.anim != "jumpRp") {
                                playerAnims.PlayAnimation("jumpRp", false);
                                playerAnims.doneAnim = true;
                            }
                        }else if (input.keydown.test(Key::Left)){
                            if (movement.velocity.x - acceleration >= -kMaxRunVelocity) {
                                movement.velocity.x -= acceleration;
                            }
                            if (collisionPlayer.onGround && playerAnims.anim != "walkL") {
                                playerAnims.PlayAnimation("walkL");
                            } else if (!collisionPlayer.onGround && playerAnims.doneAnim && playerAnims.anim != "jumpLp") {
                                playerAnims.PlayAnimation("jumpLp", false);
                                playerAnims.doneAnim = true;
                            }
                        }else{
                            if (movement.velocity.x <0){
                                movement.velocity.x = std::min(acceleration+movement.velocity.x, 0.0f);
                            }else if (movement.velocity.x >0){
                                movement.velocity.x = std::max(movement.velocity.x-acceleration, 0.0f);
                            }
                            if (collisionPlayer.onGround && playerAnims.anim != "idle") {
                                playerAnims.PlayAnimation("idle");
                            } else if (!collisionPlayer.onGround && playerAnims.doneAnim && playerAnims.anim != "jumpNp") {
                                playerAnims.PlayAnimation("jumpNp", false);
                                playerAnims.doneAnim = true;
                            }
                        }

                        //jumping
                        if (input.keydown.test(Key::Up)&&!input.lastKeydown.test(Key::Up)){
                            if (collisionPlayer.onGround){
                                movement.velocity.y = -kJumpVelocity;
                                engine->GetSoundManager().GetSound("jump").play();

                                if (input.keydown.test(Key::Right)) {
                                    playerAnims.PlayAnimation("jumpR", false, 1);
                                } else if (input.keydown.test(Key::Left)) {
                                    playerAnims.PlayAnimation("jumpL", false, 1);
                                } else {
                                    playerAnims.PlayAnimation("jumpN", false, 1);
                                }
                            } else if (collisionPlayer.onLeftWall){
                                movement.velocity.y = -kJumpVelocity;
                                movement.velocity.x = kMaxRunVelocity;
                                engine->GetSoundManager().GetSound("jump").play();
                            } else if (collisionPlayer.onRightWall){
                                movement.velocity.y = -kJumpVelocity;
                                movement.velocity.x = -kMaxRunVelocity;
                                engine->GetSoundManager().GetSound("jump").play();
                            }
                        }else if (!input.keydown.test(Key::Up)&&input.lastKeydown.test(Key::Up)&&movement.velocity.y <0){
                            movement.velocity.y = movement.velocity.y/2;
                        }
                        
                        // if (!collisionPlayer.onGround && movement.velocity.y > 0) {
                        //     movement.velocity.y += 2.0f;
                        // }
                        if (input.keydown.test(Key::Down) && !collisionPlayer.onGround && movement.velocity.y>0){
                            movement.velocity.y += kDownFallingAcceleration;
                        }

                        //wall sliding
                        if (!collisionPlayer.onGround && movement.velocity.y>0 &&((collisionPlayer.onLeftWall &&input.keydown.test(Key::Left))||(collisionPlayer.onRightWall&&input.keydown.test(Key::Right)))){
                            movement.velocity.y = std::min(movement.velocity.y, kWallFallingSpeed);
                        }
                    }
                }
                input.lastKeydown = input.keydown;
            }
        }
        return kContinue; 
    }
};

}  // namespace ECSEngine

