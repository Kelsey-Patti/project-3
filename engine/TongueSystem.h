#pragma once

#include <cmath>
#include <algorithm>
#include <SFML/Graphics.hpp>
#include "TongueComponent.h"
#include "LocationComponent.h"

namespace ECSEngine {

template <typename... Components>
class TongueSystem : public System<Components...> {
public:
    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override{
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
            tongue.tongueTip = mouth + tongue.tongueLength * tongue.tongueDirection;
        }

        if (tongue.state == TongueState::Extending) {
            tongue.tongueLength += tongue.extensionSpeed;
            if (tongue.tongueLength >= tongue.maxLength) {
                tongue.tongueLength = tongue.maxLength;
                tongue.state = TongueState::Retracting;
            }
            tongue.tongueTip = mouth + tongue.tongueLength * tongue.tongueDirection;
        } else if (tongue.state == TongueState::Retracting) {
            tongue.tongueLength -= tongue.retractionSpeed;
            if (tongue.tongueLength <= 0.f) {
                tongue.tongueLength = 0.f;
                tongue.state = TongueState::Idle;
            }
            tongue.tongueTip = mouth + tongue.tongueLength * tongue.tongueDirection;
        }

        if (tongue.state != TongueState::Idle) {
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
        }
        return kContinue;
    }
    const std::string& GetName() const override {
            static std::string name("TongueSystem");
            return name;
        }
};

} // namespace ECSEngine