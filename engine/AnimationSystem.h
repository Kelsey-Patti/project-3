#pragma once

#include "SystemManager.h"
#include "LocationComponent.h"
#include "TongueComponent.h"

namespace ECSEngine {

template <typename ...Components>
class AnimationSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name = "AnimationSystem";
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& eManager = scene->GetEntityManager();
		auto& sManager = engine->GetSpriteManager();

        for (auto e = eManager.cbegin(); e != eManager.cend(); e++) {
            if (!eManager.IsValid(e->GetID()) || !eManager.template HasComponent<AnimationComponent>(e->GetID())) {
                continue;
            }

            AnimationComponent& anim = eManager.template GetComponent<AnimationComponent>(e->GetID());

            if (eManager.template HasComponent<TongueComponent>(e->GetID())) {
                
                CollisionComponent& playerC = eManager.template GetComponent<CollisionComponent>(e->GetID());
                MovementComponent& playerM = eManager.template GetComponent<MovementComponent>(e->GetID());
                TongueComponent& playerT = eManager.template GetComponent<TongueComponent>(e->GetID());

                std::string dir = "N";
                if (playerM.velocity.x < 0) {
                    dir = "L";
                } else if (playerM.velocity.x > 0) {
                    dir = "R";
                }

                if (playerT.state == TongueState::Attached) {
                    if (playerM.velocity.x >0.7) {
                        dir = "R";
                    } else if (playerM.velocity.x < -0.7) {
                        dir = "L";
                    }else{
                        dir = "N";
                    }
                    if (anim.anim != "pull" + dir) {
                        anim.PlayAnimation("pull" + dir);
                    }
                } else if (playerC.onGround && dir == "N" && anim.anim != "idle") {
                    anim.PlayAnimation("idle");
                } else if (playerC.onGround && dir != "N" && anim.anim != "walk" + dir) {
                    anim.PlayAnimation("walk" + dir);
                } else if (!playerC.onGround && anim.doneAnim && anim.anim != "jump" + dir + "p") {
                    anim.PlayAnimation("jump" + dir + "p", false);
                    anim.doneAnim = true;
                }
            }

            SpriteComponent& spriteC = eManager.template GetComponent<SpriteComponent>(e->GetID());
            if (anim.anim == "pullL"||anim.anim == "pullR"||anim.anim == "pullN"){
                spriteC.drawOffset = {0.f, 32.f};
            }else{
                spriteC.drawOffset = {0.f, 0.f};
                }
            const Animation& frames = sManager.GetAnimation(anim.anim);
            if (!frames.empty()) {
                if (anim.framesToChange <= 0) {
                    if (!anim.currentFrame + 1 >= frames.size() || anim.repeatAnim) {
                        anim.currentFrame = (anim.currentFrame + 1) % frames.size();
                        spriteC.textureID = frames[anim.currentFrame];
                    } else if (anim.currentFrame + 1 == frames.size() || !anim.repeatAnim) {
                        anim.doneAnim = true;
                    }
                    anim.framesToChange = anim.framesPerSprite;
                } else {
                    anim.framesToChange -= 1;
                }
            }
        }
        return kContinue;
    }
};

}