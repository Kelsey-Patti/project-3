// #pragma once

// #include <unordered_map>

// #include "MathUtil.h"
// #include <SFML/Graphics/Sprite.hpp>
// #include <SFML/Graphics/Texture.hpp>

// namespace ECSEngine {

// using SpriteID = size_t;

// class SpriteManager {
// public:
//     SpriteManager() = default;
//     ~SpriteManager() = default;
//     [[nodiscard]] SpriteID RegisterTexture(const std::string& texturePath, const Rect& sourceRect);
//     sf::Sprite& GetSprite(SpriteID id);

// private:
// };

// }  // namespace ECSEngine

#pragma once

#include <unordered_map>
#include <vector>

#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Shader.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

using SpriteID = size_t;
using Animation = std::vector<SpriteID>;

class SpriteManager {
public:
    SpriteManager();
    ~SpriteManager() = default;
    // creates a sprite using the provided texturePath and sourceRect and returns the associated SpriteID
    // the SpriteID is valid for the lifetime of the engine
    [[nodiscard]] SpriteID RegisterTexture(const std::string& texturePath, const Rect& sourceRect);
	void RegisterAnimation(const std::string& name, const Animation& frames);
	void RegisterShader(const std::string& path, const std::string& name);
    // returns the sf::Sprite associated with id
    // this is valid for the lifetime of the engine
    sf::Sprite& GetSprite(SpriteID id);
	const Animation& GetAnimation(const std::string& name);
	std::shared_ptr<sf::Shader> GetShader(const std::string& name);
    sf::Texture &GetTexture() {return mTexture;};
	std::unordered_map<std::string, std::shared_ptr<sf::Shader>> mShaders;

private:
    std::vector<sf::Sprite> mSprites;
    sf::Texture mTexture;
	std::unordered_map<std::string, Animation> mAnims;
};

}  // namespace ECSEngine

