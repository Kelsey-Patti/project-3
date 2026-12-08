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
		auto& shManager = scene->GetShaderManager();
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

			sf::VertexArray& triangles = layers[spriteC.layer][spriteC.shader];

			triangles.setPrimitiveType(sf::PrimitiveType::Triangles);

			AddSprite(scene, triangles, e->GetID(), engine);
		}

		for (auto& layer : layers) {
			for (auto& batch : layer.second) {

				sf::RenderStates states;
				states.texture = &sManager.GetTexture();

				sf::Shader* shader = shManager.GetShader(batch.first);
				states.shader = shader;
				if (batch.first == "rain") {
					Rect wBounds = wManager.GetWindowBounds();
					shader->setUniform("texture", sf::Shader::CurrentTexture);
					shader->setUniform("resolution", sf::Vector2f(wBounds.width, wBounds.height));
					shader->setUniform("time", ((float)scene->GetFrame() + 300) / 60);	// since the cap is 60 fps
					float wScale = wManager.GetWorldScale();
					shader->setUniform("scale", sf::Vector2f(wScale, wScale));				// should convert a vector from window space to texture space
				}else if (batch.first == "pause_background"){
					Rect wBounds = wManager.GetWindowBounds();
					shader->setUniform("resolution", sf::Vector2f(wBounds.width, wBounds.height));
					shader->setUniform("time", ((float)scene->GetFrame() + 300) / 60);
				}

				wManager.GetWindow()->draw(batch.second, states);
			}
		}

		return kContinue;
    }
private:
	// appends 2 triangles to the given vertexarray that draw entity e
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
	void AddSprite(SceneView<Components...>* scene, sf::VertexArray& triangles, EntityID e, EngineView<Components...>* engine) {
		static const Point2D corners[6] = {{0, 0}, {0, 1}, {1, 1}, {0, 0}, {1, 1}, {1, 0}};
		SpriteComponent& spriteC = scene->GetEntityManager().template GetComponent<SpriteComponent>(e);
		LocationComponent& loc = scene->GetEntityManager().template GetComponent<LocationComponent>(e);
		sf::Sprite sprite = engine->GetSpriteManager().GetSprite(spriteC.textureID);

		Point2D drawPos = loc.loc + spriteC.drawOffset;;
		Point2D scale = spriteC.scale;
		float scalef = 1.f;
		if (spriteC.worldSpace) {
			auto& wManager = scene->GetWindowManager();
			float parallax = GetParallax(spriteC.layer);
			Point2D center = wManager.GetWorldCenter();
			drawPos = drawPos + (1.f - parallax) * center;
			drawPos = wManager.WorldToWindow(drawPos);
			scalef /= wManager.GetWorldScale();
		}
		sf::IntRect texBounds = sprite.getTextureRect();

		scale = scale * Point2D{texBounds.size.x * scalef,texBounds.size.y * scalef};

		sf::Vector2f texPos{static_cast<float>(texBounds.position.x),static_cast<float>(texBounds.position.y)};	
		sf::Vector2f texSize{static_cast<float>(texBounds.size.x),static_cast<float>(texBounds.size.y)};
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
