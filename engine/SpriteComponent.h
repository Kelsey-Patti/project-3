#pragma once

#include <bitset>
#include <unordered_map>

#include "MathUtil.h"
#include "SpriteManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

// The sprite rectangle is relative to the entity location in the world
// This is only defined if an entity also has a LocationComponent.
class SpriteComponent {
public:
    SpriteID textureID;
    Rect bounds;
    bool worldSpace;	// If false, this sprite is drawn in screen space instead of world space
	int layer =2;	
	std::string shader = "main";	
	Point2D scale = {1.f, 1.f};
	Point2D drawOffset = {0.f, 0.f};

private:
};

class AnimationComponent {
public:
	size_t currentFrame;
	std::string anim = "";
	bool repeatAnim = false;
	bool doneAnim = true;
	int framesPerSprite = 3;
	int framesToChange = 3;

	void PlayAnimation(std::string newanim, bool repeat = true, int newframesPerSprite = 3) {
		currentFrame = 0;
		anim = newanim;
		repeatAnim = repeat;
		doneAnim = false;
		framesPerSprite = newframesPerSprite;
		framesToChange = newframesPerSprite;
	}
};

}  // namespace ECSEngine