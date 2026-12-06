#pragma once

#include "scene.h"
#include "TongueComponent.h"
#include "LocationComponent.h"
#include <SFML/Graphics.hpp>
#include <cmath>

namespace ECSEngine {

template <typename... Components>
class TongueRenderSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("TongueRenderSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        (void)(engine);
        auto& entityManager = scene->GetEntityManager();
        auto& windowManager = scene->GetWindowManager();
        auto window = windowManager.GetWindow();

        for (const Entity& entity : entityManager) {
            EntityID id = entity.GetID();

            if (!entityManager.IsValid(id)) {
                continue;
            }

            if (!entityManager.template HasComponent<TongueComponent>(id) ||
                !entityManager.template HasComponent<LocationComponent>(id)) {
                continue;
            }

            TongueComponent& tongue =entityManager.template GetComponent<TongueComponent>(id);

            LocationComponent& location =entityManager.template GetComponent<LocationComponent>(id);

            if (tongue.state == TongueState::Idle) {
                continue;
            }

            Point2D mouth = location.loc + Point2D{64.f, 100.f};

            if (tongue.state == TongueState::Attached) {
                tongue.tongueTip = tongue.anchorPoint;
            } else {
                tongue.tongueTip = mouth +
                    tongue.tongueLength * tongue.tongueDirection;
            }

            Point2D start = windowManager.WorldToWindow(mouth);
            Point2D end = windowManager.WorldToWindow(tongue.tongueTip);

            Point2D diff = end - start;

            float thickness = 6.f;
            float length = Length(diff);
            float angle = std::atan2(diff.y, diff.x);

            sf::RectangleShape shape({length, thickness});

            shape.setFillColor(sf::Color(255, 100, 150));
            shape.setOrigin({0.f, thickness / 2.f});
            shape.setPosition({start.x, start.y});
            shape.setRotation(sf::radians(angle));

            window->draw(shape);
        }

        return kContinue;
    }
};

} // namespace ECSEngine