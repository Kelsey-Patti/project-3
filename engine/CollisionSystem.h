// #pragma once

// namespace ECSEngine {

// template <typename... Components>
// class CollisionSystem : public System<Components...> {
// public:
//     const std::string& GetName() const override {
//         static std::string name("CollisionSystem");
//         return name;
//     }

//     tSystemReturn Run(EngineView<Components...>* engine) override { return kContinue; }
// };

// }  // namespace ECSEngine

#pragma once

#include "ScoreComponent.h"
#include "LocationComponent.h"
#include "TongueComponent.h"

namespace ECSEngine {

template <typename... Components>
class CollisionSystem : public System<Components...> {
public:
    CollisionSystem() : screenShake{10} {}

    const std::string& GetName() const override {
        static std::string name("CollisionSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& eManager = scene->GetEntityManager();
        for (size_t i = 0; i < eManager.mEntities.size(); i++) {
            Entity e1 = eManager.mEntities[i];
            if (!eManager.IsValid(e1.GetID())) {
                continue;
            }
            if (!eManager.template HasComponent<CollisionComponent>(e1.GetID())) {
				continue;
			}
            CollisionComponent& c1 = eManager.template GetComponent<CollisionComponent>(e1.GetID());

            c1.prevOnGround = c1.onGround;
            c1.prevOnCeiling = c1.onCeiling;
            c1.prevOnLeftWall = c1.onLeftWall;
            c1.prevOnRightWall = c1.onRightWall;

            c1.onCeiling = 0;
            c1.onGround = 0;
            c1.onLeftWall = 0;
            c1.onRightWall = 0;
        }

		for (size_t i = 0; i < eManager.mEntities.size(); i++) {
            Entity& e1 = eManager.mEntities[i];
            if (!eManager.IsValid(e1.GetID())) {
                continue;
            }
            if (!eManager.template HasComponent<CollisionComponent>(e1.GetID())) {
				continue;
			}
            CollisionComponent& c1 = eManager.template GetComponent<CollisionComponent>(e1.GetID());

            for (auto j = i + 1; j < eManager.mEntities.size(); j++) {
                Entity& e2 = eManager.mEntities[j];
                if (!eManager.IsValid(e2.GetID())) {
                    continue;
                }
                if (!eManager.template HasComponent<CollisionComponent>(e2.GetID())) {
                    continue;
                }
                CollisionComponent& c2 = eManager.template GetComponent<CollisionComponent>(e2.GetID());
                if (c1.staticEntity && c2.staticEntity) {
                    continue;
                }
                
                std::vector<bool> overlaps{false, false, false, false};
                Rect box1 = c1.collisionBox;
                Rect box2 = c2.collisionBox;
                box1.topLeft = box1.topLeft+ eManager.template GetComponent<LocationComponent>(e1.GetID()).loc;
                box2.topLeft = box2.topLeft+ eManager.template GetComponent<LocationComponent>(e2.GetID()).loc;
                RectOverlap(box1, box2, overlaps);

                if (!(overlaps[0] || overlaps[1] || overlaps[2] || overlaps[3])) {
                    // collision
                    if (c1.staticEntity) {
                        if (c2.staticEntity) {
                            continue;
                        } else {
                            // c1 static, c2 not
                            StaticDynamicCollide(e1, e2, engine, scene);
                            if (eManager.template HasComponent<ScoreComponent>(e2.GetID())) {
                                bool fx = true;
                                if (eManager.template HasComponent<TongueComponent>(e2.GetID()) && eManager.template GetComponent<TongueComponent>(e2.GetID()).state == TongueState::Attached) {
                                    fx = false;
                                }
                                if (c1.doesDamage) {
                                    Damage(e2, eManager);
                                    if (eManager.template HasComponent<ScoreComponent>(e1.GetID())) {
                                        eManager.template GetComponent<ScoreComponent>(e1.GetID()).score += 1;
                                    }
                                }
                                if (c2.onGround) {
                                    MovementComponent& m2 = eManager.template GetComponent<MovementComponent>(e2.GetID());
                                    m2.velocity.y = 0;
                                    if (!c2.prevOnGround && fx) {
                                        eManager.template GetComponent<CameraShake>(e2.GetID()).offset.y = screenShake;
                                        engine->GetSoundManager().GetSound("land").play();
                                    }
                                    
                                }
                                if (c2.onLeftWall && !c2.prevOnLeftWall && fx) {
                                    eManager.template GetComponent<CameraShake>(e2.GetID()).offset.x = -screenShake;
                                    engine->GetSoundManager().GetSound("wall").play();
                                }
                                if (c2.onRightWall && !c2.prevOnRightWall && fx) {
                                    eManager.template GetComponent<CameraShake>(e2.GetID()).offset.x = screenShake;
                                    engine->GetSoundManager().GetSound("wall").play();
                                }
                            } else {
                                // not the player, bounce
                                MovementComponent& m2 = eManager.template GetComponent<MovementComponent>(e2.GetID());
                                if (c2.onGround && !c2.prevOnGround) {
                                    m2.velocity = m2.velocity * Point2D{1.f, -0.6f};
                                }
                                if ((c2.onLeftWall && !c2.prevOnLeftWall) || (c2.onRightWall && !c2.prevOnRightWall)) {
                                    m2.velocity = m2.velocity * Point2D{-0.6f, 1.f};
                                }
                            }
                        }
                    } else {
                        if (c2.staticEntity) {
                            // c1 not, c2 static
                            StaticDynamicCollide(e2, e1, engine, scene);
                            if (eManager.template HasComponent<ScoreComponent>(e1.GetID())) {
                                bool fx = true;
                                if (eManager.template HasComponent<TongueComponent>(e1.GetID()) && eManager.template GetComponent<TongueComponent>(e1.GetID()).state == TongueState::Attached) {
                                    fx = false;
                                }
                                if (c2.doesDamage) {
                                    Damage(e1, eManager);
                                    if (eManager.template HasComponent<ScoreComponent>(e2.GetID())) {
                                        eManager.template GetComponent<ScoreComponent>(e2.GetID()).score += 1;
                                    }
                                }
                                if (c1.onGround) {
                                    MovementComponent& m1 = eManager.template GetComponent<MovementComponent>(e1.GetID());
                                    m1.velocity.y = 0;
                                    if (!c1.prevOnGround && fx) {
                                        eManager.template GetComponent<CameraShake>(e1.GetID()).offset.y = screenShake;
                                        engine->GetSoundManager().GetSound("land").play();
                                    }
                                }
                                if (c1.onLeftWall && !c1.prevOnLeftWall && fx) {
                                    eManager.template GetComponent<CameraShake>(e1.GetID()).offset.x = -screenShake;
                                    engine->GetSoundManager().GetSound("wall").play();
                                }
                                if (c1.onRightWall && !c1.prevOnRightWall && fx) {
                                    eManager.template GetComponent<CameraShake>(e1.GetID()).offset.x = screenShake;
                                    engine->GetSoundManager().GetSound("wall").play();
                                }
                            } else {
                                // not the player, bounce
                                MovementComponent& m1 = eManager.template GetComponent<MovementComponent>(e1.GetID());
                                if (c1.onGround && !c1.prevOnGround) {
                                    std::cout << m1.velocity << "\n";
                                    m1.velocity = m1.velocity * Point2D{1.f, -0.6f};
                                }
                                if ((c1.onLeftWall && !c1.prevOnLeftWall) || (c1.onRightWall && !c1.prevOnRightWall)) {
                                    m1.velocity = m1.velocity * Point2D{-0.6f, 1.f};
                                }
                            }
                        } else {
                            // both dynamic
                            if (eManager.template HasComponent<ScoreComponent>(e1.GetID())) {
                                // collect e2
                                eManager.RemoveEntity(e2.GetID());
                                eManager.template GetComponent<ScoreComponent>(e1.GetID()).score++;
                                engine->GetSoundManager().GetSound("sget").play();
                            } else if (eManager.template HasComponent<ScoreComponent>(e2.GetID())) {
                                // collect e1
                                eManager.RemoveEntity(e1.GetID());
                                eManager.template GetComponent<ScoreComponent>(e2.GetID()).score++;
                                engine->GetSoundManager().GetSound("sget").play();
                            } else {
                                // 2 stars - bounce
                                MovementComponent& m1 = eManager.template GetComponent<MovementComponent>(e1.GetID());
                                MovementComponent& m2 = eManager.template GetComponent<MovementComponent>(e2.GetID());
                                // Point2D dirMul{0.6f, -0.6f};
                                // Point2D onSurface1{(1 - c1.onLeftWall) * (1 - c1.onRightWall), 1 - c1.onGround};
                                // Point2D onSurface2{(1 - c2.onLeftWall) * (1 - c2.onRightWall), 1 - c2.onGround};
                                // m1.velocity = m1.velocity * dirMul;
                                // m2.velocity = m2.velocity * dirMul;
                                // l1.loc = l1.loc + m1.velocity * onSurface1;
                                // l2.loc = l2.loc + m2.velocity * onSurface2;
                                StaticDynamicCollide(e1, e2, engine, scene);
                                m1.velocity = {0, 0};
                                m2.velocity = {0, 0};
                            }
                        }
                    }
                }
            }
        }
        return kContinue;
    }

private:
    // to be called after detecting a collision between 2 entities
    // will push the dynamic entity out of the static one based on
    // the previous frame's bounding boxes
    void StaticDynamicCollide(Entity staticO, Entity dynamic, EngineView<Components...>* engine, SceneView<Components...>* scene) {
        (void)(engine);
        auto& eManager = scene->GetEntityManager();
        CollisionComponent& c1 = eManager.template GetComponent<CollisionComponent>(staticO.GetID());
        CollisionComponent& c2 = eManager.template GetComponent<CollisionComponent>(dynamic.GetID());

        //fix stuck on corners
        MovementComponent& movement =eManager.template GetComponent<MovementComponent>(dynamic.GetID());
        bool isPlayer = eManager.template HasComponent<ScoreComponent>(dynamic.GetID());

        std::vector<bool> oldOverlaps{false, false, false, false};
        Rect box1 = c1.previousCollisionBox;
        Rect box2 = c2.previousCollisionBox;
        // box1.topLeft = box1.topLeft + eManager.template GetComponent<LocationComponent>(staticO.GetID()).loc;
        // box2.topLeft = box2.topLeft + eManager.template GetComponent<LocationComponent>(dynamic.GetID()).loc;
        RectOverlap(box1, box2, oldOverlaps);

        Rect staticBox = c1.collisionBox;
        Rect dynamicBox = c2.collisionBox;

        staticBox.topLeft = staticBox.topLeft +
            eManager.template GetComponent<LocationComponent>(staticO.GetID()).loc;

        dynamicBox.topLeft = dynamicBox.topLeft +
            eManager.template GetComponent<LocationComponent>(dynamic.GetID()).loc;

        if (oldOverlaps[2] && !oldOverlaps[0] && !oldOverlaps[1]) {
            c2.onCeiling = 1;
            if (isPlayer && movement.velocity.y < 0.f) {
                movement.velocity.y = 0.f;
            }
            //float diff = c2.collisionBox.topLeft.y - (c1.collisionBox.topLeft.y + c1.collisionBox.height);
            float diff = dynamicBox.topLeft.y- (staticBox.topLeft.y + staticBox.height);
            LocationComponent& l2 = eManager.template GetComponent<LocationComponent>(dynamic.GetID());
            l2.loc = l2.loc - Point2D(0.f, diff);
        } else if (oldOverlaps[3]) {
            c2.onGround = 1;
            float diff = dynamicBox.topLeft.y + dynamicBox.height- staticBox.topLeft.y;
            LocationComponent& l2 = eManager.template GetComponent<LocationComponent>(dynamic.GetID());
            l2.loc = l2.loc - Point2D(0.f, diff + 1);
        }

        // if no longer overlapping, end
        std::vector<bool> overlaps{false, false, false, false};
        Rect nbox1 = c1.collisionBox;
        Rect nbox2 = c2.collisionBox;
        nbox1.topLeft = nbox1.topLeft+ eManager.template GetComponent<LocationComponent>(staticO.GetID()).loc;
        nbox2.topLeft = nbox2.topLeft+ eManager.template GetComponent<LocationComponent>(dynamic.GetID()).loc;
        RectOverlap(nbox1, nbox2, overlaps);
        if (overlaps[0] || overlaps[1] || overlaps[2] || overlaps[3]) {
            return;
        }

        else if (oldOverlaps[1]) {
            c2.onRightWall = 1;
            if (isPlayer && movement.velocity.x > 0.f) {
                movement.velocity.x = 0.f;
            }
            float diff = dynamicBox.topLeft.x + dynamicBox.width - staticBox.topLeft.x;
            LocationComponent& l2 = eManager.template GetComponent<LocationComponent>(dynamic.GetID());
            l2.loc = l2.loc - Point2D{diff + 1, 0.f};
        } else if (oldOverlaps[0]) {
            c2.onLeftWall = 1;
            if (isPlayer && movement.velocity.x < 0.f) {
                movement.velocity.x = 0.f;
            }
            float diff = dynamicBox.topLeft.x - (staticBox.topLeft.x + staticBox.width);
            LocationComponent& l2 = eManager.template GetComponent<LocationComponent>(dynamic.GetID());
            l2.loc = l2.loc - Point2D{diff - 1, 0.f};
        }
    }

    void Damage(Entity e, EntityManager<Components...>& eManager) {
        if (eManager.template HasComponent<RespawnComponent>(e.GetID())) {
            RespawnComponent r = eManager.template GetComponent<RespawnComponent>(e.GetID());
            LocationComponent& l = eManager.template GetComponent<LocationComponent>(e.GetID());
            MovementComponent& m = eManager.template GetComponent<MovementComponent>(e.GetID());

            l.loc = r.loc;
            m.velocity = {0, 0};
        } else {
            eManager.RemoveEntity(e.GetID());
        }
    }

    // detects overlaps between rects and returns whether there is a
    // separation in each direction using ret, in the following order:
    // ret[0]: r1 is to the left of r2
    // ret[1]: r1 is to the right of r2
    // ret[2]: r1 is above r2
    // ret[3]: r1 is below r2
    void RectOverlap(Rect r1, Rect r2, std::vector<bool> &ret) {
        ret[0] = ret[1] = ret[2] = ret[3] = false;
        if (r1.topLeft.x >= r2.topLeft.x + r2.width) {
            ret[1] = true;
        }
        if (r1.topLeft.x + r1.width < r2.topLeft.x) {
            ret[0] = true;
        }
        if (r1.topLeft.y + r1.height < r2.topLeft.y) {
            ret[2] = true;
        }
        if (r1.topLeft.y >= r2.topLeft.y + r2.height) {
            ret[3] = true;
        }
    }

    float screenShake;
};

}  // namespace ECSEngine
