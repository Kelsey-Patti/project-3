#pragma once

#include <unordered_map>
#include <vector>
#include <memory>
#include <string>   
#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Shader.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

using SpriteID = size_t;
using Animation = std::vector<SpriteID>;

class SpriteManager {
public:

    // GetSprite: References may become invalid when new sprites are registered.

    // GetTexture: Valid for the lifetime of the SpriteManager.

    // GetAnimation: Owned by the SpriteManager.
    SpriteManager();
    ~SpriteManager() = default;
    // creates a sprite using the provided texturePath and sourceRect and returns the associated SpriteID
    // the SpriteID is valid for the lifetime of the engine
    [[nodiscard]] SpriteID RegisterTexture(const std::string& texturePath, const Rect& sourceRect);
	void RegisterAnimation(const std::string& name, const Animation& frames);
    // returns the sf::Sprite associated with id
    // this is valid for the lifetime of the engine
    sf::Sprite& GetSprite(SpriteID id);
	const Animation& GetAnimation(const std::string& name);
    sf::Texture &GetTexture() {return mTexture;};

private:
    std::vector<sf::Sprite> mSprites;
	std::unordered_map<std::string, Animation> mAnims;

    int mRowMinY;
    int mRowMaxY;
    int mColMinX;
    sf::Texture mTexture;
    std::unordered_map<std::string, SpriteID> mSpriteMap;
};

}  // namespace ECSEngine