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
#include <SFML/Graphics/Image.hpp>
#include "SpriteManager.h"

namespace ECSEngine {

SpriteManager::SpriteManager() : mTexture{sf::Vector2u{2048, 2048}}, mFreeSpace{1} {
    sf::Vector2u texSize = mTexture.getSize();
    mFreeSpace[0] = {{0, 0}, (float)texSize.x, (float)texSize.y};
}

SpriteID SpriteManager::RegisterTexture(const std::string& texturePath, const Rect& sourceRect) {
    // update to combine into big texture
    if (!mFileLocations.contains(texturePath)) {
        sf::Image newFile{texturePath};
        sf::Vector2u imageSize = newFile.getSize();
        bool placed = false;
        Rect spaceFilled;
        while (!placed) {
            for (auto i = mFreeSpace.begin(); i != mFreeSpace.end(); i++) {
                Rect& space = *i;
                if (space.width >= imageSize.x && space.height >= imageSize.y) {
                    placed = true;
                    mTexture.update(newFile, {(unsigned int)space.topLeft.x, (unsigned int)space.topLeft.y});
                    mFileLocations[texturePath] = {(unsigned int)space.topLeft.x, (unsigned int)space.topLeft.y};
                    spaceFilled = space;
                    mFreeSpace.erase(i);
                    break;
                }
            }
            if (!placed) {
                std::cout << "resizing main texture\n";
                sf::Vector2u texSize = mTexture.getSize();
                for (Rect& space : mFreeSpace) {
                    if (space.topLeft.x + space.width >= texSize.x) {
                        space.width += texSize.x;
                    }
                    if (space.topLeft.y + space.height >= texSize.y) {
                        space.height += texSize.y;
                    }
                }
                if (!mTexture.resize(texSize * 2u)) {
                    std::cout << "error resizing main texture\n";
                }
            }
        }
        mFreeSpace.emplace_back(Rect{spaceFilled.topLeft + Point2D{(int)imageSize.x, 0}, spaceFilled.width - imageSize.x, (float)imageSize.y});
        mFreeSpace.emplace_back(Rect{spaceFilled.topLeft + Point2D{0, (int)imageSize.y}, spaceFilled.width, spaceFilled.height - imageSize.y});
    }
    sf::Vector2u fileLoc = mFileLocations[texturePath];

    SpriteID id = mSprites.size();
    Rect bounds = sourceRect + Point2D{(float)fileLoc.x, (float)fileLoc.y};
    mSprites.emplace_back(bounds);
    return id;
}

Rect& SpriteManager::GetSprite(SpriteID id) {
    return mSprites[id];
}

void SpriteManager::RegisterAnimation(const std::string& name, const Animation& frames) {
	mAnims[name] = {frames};
}

Animation& SpriteManager::GetAnimation(const std::string& name) {
	return mAnims[name];
}

}  // namespace ECSEngine