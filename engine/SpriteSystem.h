// #pragma once

// #include <bitset>
// #include <unordered_map>

// #include "CameraComponent.h"
// #include "EntityManager.h"
// #include "MathUtil.h"
// #include "SpriteManager.h"
// #include "SystemManager.h"
// #include <SFML/Graphics/Sprite.hpp>
// #include <SFML/Graphics/Texture.hpp>

// namespace ECSEngine {

// template <typename... Components>
// class SpriteSystem : public System<Components...> {
// public:
//     const std::string& GetName() const override {
//         static std::string name("SpriteSystem");
//         return name;
//     }

//     tSystemReturn Run(EngineView<Components...>* engine) override { return kContinue; }
// };

// }  // namespace ECSEngine

#pragma once

#include <bitset>
#include <unordered_map>

#include "scene.h"
#include "CameraComponent.h"
#include "EntityManager.h"
#include "MathUtil.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

template <typename... Components>
class SpriteSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("SpriteSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& eManager = scene->GetEntityManager();
        auto& wManager = scene->GetWindowManager();
        for (auto e = eManager.cbegin(); e != eManager.cend(); e++) {
            if (!eManager.IsValid(e->GetID()) || !eManager.template HasComponent<SpriteComponent>(e->GetID())) {
                continue;
            }
            SpriteComponent& spriteC = eManager.template GetComponent<SpriteComponent>(e->GetID());

			// if AnimationComponent, animate
			if (eManager.template HasComponent<AnimationComponent>(e->GetID())) {
				AnimationComponent& anim = eManager.template GetComponent<AnimationComponent>(e->GetID());
				const Animation& frames = engine->GetSpriteManager().GetAnimation(anim.anim);
				anim.currentFrame = (anim.currentFrame + 1) % frames.size();
				spriteC.textureID = frames[anim.currentFrame];
			}

            // in provided files, it says SpriteComponent only exists when LocationComponent does
            LocationComponent loc = eManager.template GetComponent<LocationComponent>(e->GetID());
            sf::Sprite sprite = engine->GetSpriteManager().GetSprite(spriteC.textureID);
            if (spriteC.worldSpace) {
                float scale = 1.0f / wManager.GetWorldScale();
                sprite.setScale({scale, scale});
                Point2D wLoc = wManager.WorldToWindow(loc.loc);
                sprite.setPosition({wLoc.x, wLoc.y});
            } else {
                sprite.setPosition({loc.loc.x, loc.loc.y});
            }

            wManager.GetWindow()->draw(sprite);
        }
        return kContinue;
    }
private:
	// appends 2 triangles to the given vertexarray that draw entity e
	void AddSprite(SceneView<Components...>* scene, sf::VertexArray& triangles, EntityID e) {
		static const Point2D corners[6] = {{0, 0}, {0, 1}, {1, 1}, {0, 0}, {1, 1}, {1, 0}};
		SpriteComponent& spriteC = scene->GetEntityManager().template GetComponent<SpriteComponent>(e);
		LocationComponent& loc = scene->GetEntityManager().template GetComponent<LocationComponent>(e);
		sf::Sprite sprite = scene->GetSpriteManager().GetSprite(spriteC.textureID);
		Point2D drawPos = spriteC.bounds.topLeft;
		Point2D scale = {1, 1};
		if (spriteC.worldSpace) {
			drawPos = drawPos + scene->GetWindowManager().WorldToWindow(loc.loc);
			float scalef = 1.0f / scene->GetWindowManager().GetWorldScale();
			scale = {scalef, scalef};
		} else {
			drawPos = drawPos + loc.loc;
		}
		scale = scale * Point2D{spriteC.bounds.width, spriteC.bounds.height};
		sf::IntRect texBounds = sprite.getTextureRect();
		sf::Vector2f texPos = texBounds.position;
		sf::Vector2f texSize = texBounds.size;
		for (int i = 0; i < 6; i++) {
			sf::Vertex v;
			Point2D vPos = drawPos + corners[i] * scale;
			v.position = {vPos.x, vPos.y};
			v.texCoords = texPos + sf::Vector2f{texSize.x * corners[i].x, texSize.y * corners[i].y};
			triangles.append(v);
		}
	}
};

}  // namespace ECSEngine
