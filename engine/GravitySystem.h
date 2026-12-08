#pragma once

#include "scene.h"
namespace ECSEngine
{

template <typename... Components>
class GravitySystem : public System<Components...> {
public:
	const std::string & GetName() const override
	{ static std::string name("GravitySystem"); return name; }
	
	tSystemReturn Run(EngineView<Components...> *engine, SceneView<Components...> *scene) override
	{
		(void)(engine);
		auto& eManager = scene->GetEntityManager();
		for (auto e = eManager.begin(); e != eManager.end(); e++) {
			if (!eManager.template HasComponent<GravityComponent>(e->GetID())) {
				continue;
			}
			GravityComponent& grav = eManager.template GetComponent<GravityComponent>(e->GetID());
			// if something has a GravityComponent, it should also have a MovementComponent
			MovementComponent& vel = eManager.template GetComponent<MovementComponent>(e->GetID());

			if (grav.disabledTimer > 0) {
				grav.disabledTimer--;
			} else {
				float mul = vel.velocity.y > 0 ? 1.5f : 1.f;
				vel.velocity = vel.velocity + Point2D(grav.acceleration.x * mul, grav.acceleration.y * mul);
				if (vel.velocity.y > 0.f) {
    				vel.velocity.y *= 0.95f;
				}
			}
		}
		return kContinue;
	}
	
};


}



