// #pragma once

// namespace ECSEngine {

// template <typename... Components>
// class SpawnSystem : public System<Components...> {
// public:
//     const std::string& GetName() const override {
//         static std::string name("SpawnSystem");
//         return name;
//     }

//     tSystemReturn Run(EngineView<Components...>* engine) override { return kContinue; }
// };

// }  // namespace ECSEngine

#pragma once
#include <random>
#include <vector>
#include <cstdlib>
#include <cmath>

#include "scene.h"
namespace ECSEngine {

template <typename... Components>
class SpawnSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("SpawnSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        sf::VertexArray vertices(sf::PrimitiveType::Triangles);
        auto& entityManager = scene->GetEntityManager();
        std::vector<EntityID> spawners;
        for (const Entity& entity: entityManager){
            EntityID id = entity.GetID();
            if (entityManager.IsValid(id)&&entityManager.template HasComponent<SpawnComponent>(id)){
                SpawnComponent& spawn = entityManager.template GetComponent<SpawnComponent>(entity.GetID());

                if (spawn.totalSpawns>0){
                    spawn.timeToNextSpawn--;
                    if (spawn.timeToNextSpawn<=0){
                        spawners.push_back(id);
                        spawn.timeToNextSpawn = spawn.timeBetweenSpawns;
                        spawn.totalSpawns--;
                    }
                } else {
                    entityManager.RemoveEntity(id);
                }
            }
        }
        for (EntityID spawnerID : spawners){

            auto spawn = entityManager.template GetComponent<SpawnComponent>(spawnerID);
            LocationComponent spawnLocation = entityManager.template GetComponent<LocationComponent>(spawnerID);

            EntityID spawnedID = entityManager.CreateEntity(spawn.spawnType);

            LocationComponent location;
            location.loc = spawnLocation.loc;
            entityManager.template AddComponent<LocationComponent>(spawnedID, location);

            ParticleComponent particle;
            particle.acceleration = {0, 5000};
            particle.velocity = {std::rand() % 1001 - 500, std::rand() % 2001 - 1000};
            particle.lifetime = 5;
            entityManager.template AddComponent<ParticleComponent>(spawnedID, particle);

            SpriteComponent spriteComponent;
            spriteComponent.textureID = spawn.spawnTextureID;
            spriteComponent.worldSpace = true;
            auto& sprite = engine->GetSpriteManager().GetSprite(spawn.spawnTextureID);
            auto bounds = sprite.getLocalBounds();
            spriteComponent.bounds.topLeft = {bounds.position.x, bounds.position.y};
            spriteComponent.bounds.width = bounds.size.x;
            spriteComponent.bounds.height = bounds.size.y;
            entityManager.template AddComponent<SpriteComponent>(spawnedID, spriteComponent);
        }

        for (const Entity& e : entityManager) {
            if (entityManager.IsValid(e.GetID()) && entityManager.template HasComponent<ParticleComponent>(e.GetID())) {
                ParticleComponent& p = entityManager.template GetComponent<ParticleComponent>(e.GetID());
                if (p.lifetime <= 0) {
                    entityManager.RemoveEntity(e.GetID());
                    continue;
                }
                LocationComponent& l = entityManager.template GetComponent<LocationComponent>(e.GetID());
                l.loc.x = std::fma(p.velocity.x, engine->DeltaTime().asSeconds(), l.loc.x);
                l.loc.y = std::fma(p.velocity.y, engine->DeltaTime().asSeconds(), l.loc.y);
                p.velocity.x = std::fma(p.acceleration.x, engine->DeltaTime().asSeconds(), p.velocity.x);
                p.velocity.y = std::fma(p.acceleration.y, engine->DeltaTime().asSeconds(), p.velocity.y);
                p.lifetime -= engine->DeltaTime().asSeconds();
            }
        }
        return kContinue; 
    }
};

}  // namespace ECSEngine
