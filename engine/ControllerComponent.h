#pragma once

#include "Entity.h"

namespace ECSEngine {

struct GameControllerComponent {
    // does nothing, used to signal that an entity performs certain tasks
    EntityID entity;
    std::string gResourcePath;
};

}