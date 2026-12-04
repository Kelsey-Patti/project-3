#include "ShaderManager.h"
#include <iostream>

namespace ECSEngine {

void ShaderManager::RegisterShader(const std::string& shaderPath, const std::string& shaderName) {
    if (mShaders.contains(shaderName)) {
        return;
    }
    auto& shader = mShaders[shaderName];

    if (!shader.loadFromFile(shaderPath, sf::Shader::Type::Fragment)) {
        std::cerr << "Failed to load shader: "<< shaderPath << "\n";
        mShaders.erase(shaderName);
    }
}

sf::Shader* ShaderManager::GetShader(const std::string& shaderName) {
    auto it = mShaders.find(shaderName);
    if (it == mShaders.end()) {
        return nullptr;
    }
    return &it->second;
}

} // namespace ECSEngine