// #include "SpriteManager.h"

// namespace ECSEngine {

// SpriteID SpriteManager::RegisterTexture(const std::string& texturePath, const Rect& sourceRect) {
//     return 0;
// }

// sf::Sprite& SpriteManager::GetSprite(SpriteID id) {
//     static sf::Texture dummyTexture;
//     static sf::Sprite dummy(dummyTexture);
//     return dummy;
// }

// }  // namespace ECSEngine
#include "SpriteManager.h"

namespace ECSEngine {

SpriteID SpriteManager::RegisterTexture(const std::string& texturePath, const Rect& sourceRect) {
    // update to combine into big texture

    SpriteID id = mSprites.size();
    sf::IntRect bounds{{static_cast<int>(sourceRect.topLeft.x), static_cast<int>(sourceRect.topLeft.y)}, {static_cast<int>(sourceRect.width), static_cast<int>(sourceRect.height)}};
    mSprites.emplace_back(sf::Sprite(mTexture, bounds));
    return id;
}

sf::Sprite& SpriteManager::GetSprite(SpriteID id) {
    return mSprites[id];
}

void SpriteManager::RegisterAnimation(const std::string& name, const Animation& frames) {
	mAnims[name] = {frames};
}

const Animation& SpriteManager::GetAnimation(const std::string& name) {
	return mAnims[name];
}

void SpriteManager::RegisterShader(const std::string& path, const std::string& name) {
	mShaders[name] = std::make_shared<sf::Shader>();
    if (!mShaders[name]->loadFromFile(path, sf::Shader::Type::Fragment)) {
        std::cout << "Failed to load shader at " << path << "\n";
    }
}

std::shared_ptr<sf::Shader> SpriteManager::GetShader(const std::string& name) {
	return mShaders[name];
}

}  // namespace ECSEngine

