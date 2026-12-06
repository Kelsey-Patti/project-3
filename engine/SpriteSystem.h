#pragma once

#include <bitset>
#include <unordered_map>
#include <algorithm>

#include "scene.h"
#include "CameraComponent.h"
#include "EntityManager.h"
#include "MathUtil.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include "ShaderManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <map>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/Graphics/RenderStates.hpp>
#include "SpriteComponent.h"
#include "LocationComponent.h"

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
		auto& sManager = engine->GetSpriteManager();
		std::map<int, std::map<std::string, sf::VertexArray>> layers;

        for (auto e = eManager.cbegin(); e != eManager.cend(); e++) {
            if (!eManager.IsValid(e->GetID()) || !eManager.template HasComponent<SpriteComponent>(e->GetID())) {
                continue;
            }
            SpriteComponent& spriteC = eManager.template GetComponent<SpriteComponent>(e->GetID());

			// if AnimationComponent, animate
			if (eManager.template HasComponent<AnimationComponent>(e->GetID())) {
				AnimationComponent& anim = eManager.template GetComponent<AnimationComponent>(e->GetID());
				const Animation& frames = engine->GetSpriteManager().GetAnimation(anim.anim);
				if (!frames.empty()) {
					anim.currentFrame = (anim.currentFrame + 1) % frames.size();
					spriteC.textureID = frames[anim.currentFrame];
				}
			}

			sf::VertexArray& triangles = layers[spriteC.layer][spriteC.shader];

			triangles.setPrimitiveType(sf::PrimitiveType::Triangles);

			AddSprite(scene, triangles, e->GetID(), engine);
		}

		for (auto& layer : layers) {
			for (auto& batch : layer.second) {

				sf::RenderStates states;
				states.texture = &sManager.GetTexture();

				auto shader = sManager.GetShader(batch.first);
				states.shader = shader.get();

				wManager.GetWindow()->draw(batch.second, states);
			}
		}

		return kContinue;
    }
private:
	float GetParallax(int layer) {
		switch (layer) {
			case -1: return 0.1f;
			case  0: return 0.25f;
			case  1: return 0.5f;
			case  2: return 1.f;
			case  3: return 1.5f;
			default: return 1.f;
		}
	}

	// appends 2 triangles to the given vertexarray that draw entity e
	void AddSprite(SceneView<Components...>* scene, sf::VertexArray& triangles, EntityID e, EngineView<Components...>* engine) {
		static const Point2D corners[6] = {{0, 0}, {0, 1}, {1, 1}, {0, 0}, {1, 1}, {1, 0}};
		SpriteComponent& spriteC = scene->GetEntityManager().template GetComponent<SpriteComponent>(e);
		LocationComponent& loc = scene->GetEntityManager().template GetComponent<LocationComponent>(e);
		Point2D drawPos = spriteC.bounds.topLeft;
		Point2D scale = {1, 1};
		if (spriteC.worldSpace) {
			drawPos = drawPos + scene->GetWindowManager().WorldToWindow(loc.loc);
			float scalef = spriteC.scale / scene->GetWindowManager().GetWorldScale();
			scale = {scalef, scalef};
		} else {
			drawPos = drawPos + loc.loc;
		}
		scale = scale * Point2D{spriteC.bounds.width, spriteC.bounds.height};
		Rect texBounds = engine->GetSpriteManager().GetSprite(spriteC.textureID);
		sf::Vector2f texPos = {texBounds.topLeft.x, texBounds.topLeft.y};
		sf::Vector2f texSize = {texBounds.width, texBounds.height};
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
