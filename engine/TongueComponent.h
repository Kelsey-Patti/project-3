#pragma once

#include "MathUtil.h"

namespace ECSEngine {

enum class TongueState {
    Idle,
    Extending,
    Retracting
};

class TongueComponent {
public:
    TongueState state = TongueState::Idle;
    Point2D tongueTip{0.f, 0.f};
    Point2D tongueBase{0.f, 0.f};
    Point2D tongueDirection{0.f, 0.f};
    Point2D anchorPoint{0.f, 0.f};
    float tongueLength = 0.f;
    float maxLength = 400.f;
    float extensionSpeed = 25.f;
    float retractionSpeed = 25.f;
    float pullSpeed = 15.f;
};
} // namespace ECSEngine