#pragma once

#include "MathUtil.h"
#include "SpriteManager.h"

namespace ECSEngine {

enum class TongueState {
    Idle,
    Extending,
    Retracting,
    Attached
};

class TongueComponent {
public:
    TongueState state = TongueState::Idle;
    Point2D tongueTip{0.f, 0.f};
    Point2D tongueBase{0.f, 0.f};
    Point2D tongueDirection{0.f, 0.f};
    Point2D anchorPoint{0.f, 0.f};
    float tongueLength = 0.f;
    float maxLength = 450.f;
    float extensionSpeed = 45.f;
    float retractionSpeed = 25.f;
    float restLength = 0.f;
    float minLength = 30.f;
    float reelSpeed = 10.f;
    SpriteID slobber = 0;
};
} // namespace ECSEngine