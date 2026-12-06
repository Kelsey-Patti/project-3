#include <algorithm>
#include <stdexcept>
#include <string>
#include "SpriteManager.h"

namespace ECSEngine {

SpriteManager::SpriteManager() : mRowMinY(0), mRowMaxY(0), mColMinX(0) {
    if (!mTexture.resize({4096, 4096})) {
        std::cerr << "Failed to create texture atlas\n";
    }
}
SpriteID SpriteManager::RegisterTexture(const std::string& texturePath, const Rect& sourceRect) {
    // update to combine into big texture

    std::string key = texturePath + ":" +
    std::to_string(sourceRect.topLeft.x) + ":" +
    std::to_string(sourceRect.topLeft.y) + ":" +
    std::to_string(sourceRect.width) + ":" +
    std::to_string(sourceRect.height);
    if (mSpriteMap.find(key) != mSpriteMap.end()) {
        return mSpriteMap.at(key);
    }

    sf::IntRect bounds{
        {static_cast<int>(sourceRect.topLeft.x),
         static_cast<int>(sourceRect.topLeft.y)},
        {static_cast<int>(sourceRect.width),
         static_cast<int>(sourceRect.height)}
    };

    sf::Texture tex;
    if (!tex.loadFromFile(texturePath, false, bounds)) {
        throw std::runtime_error("Failed to load sprite: " + texturePath);
    }

    int width = static_cast<int>(tex.getSize().x);
    int height = static_cast<int>(tex.getSize().y);

    // Start a new row if the sprite doesn't fit horizontally
    if (mColMinX + width > static_cast<int>(mTexture.getSize().x)) {
        mRowMinY = mRowMaxY;
        mColMinX = 0;
    }

    // Make sure there is enough space in the atlas
    if (width > static_cast<int>(mTexture.getSize().x) || mRowMinY + height > static_cast<int>(mTexture.getSize().y)) {
        throw std::runtime_error("Texture atlas is full");
    }

    // Copy the sprite into the atlas
    mTexture.update(tex, {static_cast<unsigned int>(mColMinX),static_cast<unsigned int>(mRowMinY)});

    // Create a sprite referencing its region in the atlas
    sf::IntRect atlasBounds{{mColMinX, mRowMinY},{width, height}};

    SpriteID id = mSprites.size();
    mSprites.emplace_back(mTexture, atlasBounds);

    // Update the position for the next sprite
    mColMinX += width;
    mRowMaxY = std::max(mRowMaxY, mRowMinY + height);
    mSpriteMap[key] = id;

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