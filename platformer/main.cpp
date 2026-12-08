#include <fstream>
#include <regex>

#include "CameraSystem.h"
#include "CollisionComponent.h"
#include "CollisionLateSystem.h"
#include "CollisionSystem.h"
#include "ECSEngine.h"
#include "EntityManager.h"
#include "GravitySystem.h"
#include "InputComponent.h"
#include "InputSystem.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "MovementSystem.h"
#include "ScoreComponent.h"
#include "ScoreSystem.h"
#include "SpawnComponent.h"
#include "SpawnSystem.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SpriteSystem.h"
#include "scene.h"
#include "TongueComponent.h"
#include "TongueSystem.h"
#include "TongueRenderSystem.h"

std::string gResourcePath = "assets/";
#define COMPONENTS                                                                             \
    ECSEngine::LocationComponent, ECSEngine::MovementComponent, ECSEngine::CollisionComponent, \
        ECSEngine::SpriteComponent, ECSEngine::SpawnComponent, ECSEngine::CameraComponent,     \
        ECSEngine::CameraFollower, ECSEngine::InputComponent, ECSEngine::GravityComponent,     \
        ECSEngine::CameraShake, ECSEngine::ScoreComponent, ECSEngine::RespawnComponent, ECSEngine::TongueComponent, ECSEngine::AnimationComponent
using Engine = ECSEngine::ECSEngine<COMPONENTS>;

void LoadMap(Engine& engine,ECSEngine::SceneView<COMPONENTS>* scene,const std::string& path,const std::string& file,int layer = 2) {
    std::ifstream map(path + file);
    std::string line;
    std::smatch m;

    const std::regex dict("dictionary (\\d)");
    if (!map.is_open()) {
        std::cerr << "Cannot open: " << path + file << std::endl;
        return;
    }

    if (!std::getline(map, line) || !std::regex_match(line, m, dict)) {
        std::cerr << "Invalid map header: " << file << std::endl;
        return;
    }
    int type = std::stoi(m[1].str());
    // get char-tile maps
    // tile line is of the form:
    // [char] [filename] [spritesheet top-left x] [spritesheet top-left y] [spritesheet width] [spritesheet height]
    // if dict type is 2, then also has
    // [bounding box top-left x] [bounding box top-left y] [bounding box width] [bounding box height]
    std::unordered_map<char, ECSEngine::SpriteComponent> tiles;
    std::unordered_map<char, ECSEngine::Rect> tileBB;
    std::regex tile;
    if (type == 1) {
        tile = std::regex("(.) ([^ ]*) (\\d*) (\\d*) (\\d*) (\\d*)");
    } else {
        tile = std::regex("(.) ([^ ]+) (\\d+) (\\d+) (\\d+) (\\d+) (-?\\d+) (-?\\d+) (\\d+) (\\d+)");
    }
    std::getline(map, line);
    

    while (std::regex_match(line, m, tile)) {
        std::string tileChar = m[1].str();
        std::string filename = m[2].str();
        int tlx = std::stoi(m[3].str());
        int tly = std::stoi(m[4].str());
        int w = std::stoi(m[5].str());
        int h = std::stoi(m[6].str());
        ECSEngine::Rect sBounds{{tlx, tly}, static_cast<float>(w), static_cast<float>(h)};
        ECSEngine::SpriteID sId = engine.GetSpriteManager().RegisterTexture(path + filename, sBounds);
        tiles[tileChar[0]] = {sId, ECSEngine::Rect{{0.f, 0.f}, static_cast<float>(w), static_cast<float>(h)}, true, layer};

        if (type == 2) {
            int bbx = std::stoi(m[7].str());
            int bby = std::stoi(m[8].str());
            int bbw = std::stoi(m[9].str());
            int bbh = std::stoi(m[10].str());
            ECSEngine::Rect bb{{bbx, bby}, static_cast<float>(bbw), static_cast<float>(bbh)};
            tileBB[tileChar[0]] = bb;
        }
        std::getline(map, line);
    }

    // size is in tiles
    
    const std::regex mapDim("map origin (-?\\d+) (-?\\d+) tile (\\d+) (\\d+) size (\\d+) (\\d+)"); //const std::regex mapDim("map origin (\\d*) (\\d*) tile (\\d*) (\\d*) size (\\d*) (\\d*)");
    if (!std::regex_match(line, m, mapDim)) {
        std::cout << "Failed to parse map dimensions: [" << line << "]" << std::endl;
        return;
    }
    
    int ox = std::stoi(m[1].str());
    int oy = std::stoi(m[2].str());
    int tw = std::stoi(m[3].str());
    int th = std::stoi(m[4].str());
    int mw = std::stoi(m[5].str());
    int mh = std::stoi(m[6].str());
    ECSEngine::Point2D origin(ox, oy);
    ECSEngine::Point2D tileSize(tw, th);
    ECSEngine::SpriteID star = engine.GetSpriteManager().RegisterTexture(path + "spritesheet-tiles-default.png", {{640.f, 320.f}, 64.f, 64.f});

    std::getline(map, line);
    for (int row = 0; row < mh; row++) {
        for (int col = 0; col < mw; col++) {
            char cTile = line[col];
            if (tiles.find(cTile)==tiles.end()){
                continue;
            }
            ECSEngine::EntityID eTile = scene->GetEntityManager().CreateEntity(std::string("tile ") + cTile);
            ECSEngine::Point2D pos(origin.x+col*tileSize.x, origin.y+row*tileSize.y); //= origin + tileSize * ECSEngine::Point2D{row, col};
            scene->GetEntityManager().AddComponent<ECSEngine::LocationComponent>(eTile, {pos});
            scene->GetEntityManager().AddComponent<ECSEngine::SpriteComponent>(eTile, tiles[cTile]);

            if (type == 2) {
                uint8_t dmg = cTile == 'x' ? 1 : 0;
                ECSEngine::CollisionComponent coll{1, dmg, 0, 0, 0, 0, 0, 0, 0, 0, tileBB[cTile], tileBB[cTile]};
                scene->GetEntityManager().AddComponent<ECSEngine::CollisionComponent>(eTile, coll);
            } else {
                scene->GetEntityManager().GetComponent<ECSEngine::SpriteComponent>(eTile).shader = "rain";
            }
            if (cTile == 'S') {
                // this is a spawner
                ECSEngine::SpawnComponent sp{eTile, "Star", star, 120, 60, 10};
                scene->GetEntityManager().AddComponent<ECSEngine::SpawnComponent>(eTile, sp);
            }
        }

        std::getline(map, line);
    }
}

int main(int argc, char* argv[]) {
    if (argc >= 3 && argv[1] == std::string("-path")) {
        gResourcePath = argv[2];
    }
    std::cout << "Usage: " << argv[0] << " [-path resource_path]\n";
    std::cout << "Using resource path: " << gResourcePath << "\n";

    // Engine test code
    Engine engine(1024, 768, "Test Engine");
    auto scene = engine.MakeScene();
    engine.AddScene(scene);
    scene->GetWindowManager().GetWindow()->setFramerateLimit(60);
    sf::ContextSettings settings = scene->GetWindowManager().GetWindow()->getSettings();
    std::cout << "OpenGL version: " << settings.majorVersion << "." << settings.minorVersion << "\n";
    scene->GetWindowManager().SetWorldCenter({0.f, 384.f});

    // Load sounds
    engine.GetSoundManager().RegisterSound(gResourcePath + "footstep_grass_003.ogg", "land");
    engine.GetSoundManager().RegisterSound(gResourcePath + "footstep_snow_001.ogg", "wall");
    engine.GetSoundManager().RegisterSound(gResourcePath + "sfx_gem.ogg", "sget");
    engine.GetSoundManager().RegisterSound(gResourcePath + "sfx_jump.ogg", "jump");

    // Load shaders
    scene->GetShaderManager().RegisterShader(gResourcePath + "default.frag", "main");
    scene->GetShaderManager().RegisterShader(gResourcePath + "rain.frag", "rain");

    // Load maps
    LoadMap(engine, scene.get(), gResourcePath, "forest_far.map", -1);
    LoadMap(engine, scene.get(), gResourcePath, "forest_middle.map", 0);
    LoadMap(engine, scene.get(), gResourcePath, "forest_near.map", 1);

    LoadMap(engine, scene.get(), gResourcePath, "frog_world.map", 2);

    // Place player
    ECSEngine::Rect frogBox{{0.f, 0.f}, 32.f, 32.f};
    auto frogTile = [frogBox](int row, int col) { return frogBox + ECSEngine::Point2D(32 * row, 32 * col); };
    ECSEngine::Point2D playerPos(480.f, 512.f);
    ECSEngine::EntityID player = scene->GetEntityManager().CreateEntity("player");
    scene->GetEntityManager().AddComponent<ECSEngine::LocationComponent>(player, {playerPos});
    scene->GetEntityManager().AddComponent<ECSEngine::RespawnComponent>(player, {playerPos});
    scene->GetEntityManager().AddComponent<ECSEngine::MovementComponent>(player, {{0, 0}});
    scene->GetEntityManager().AddComponent<ECSEngine::GravityComponent>(player, {{0.f, 1.5f}, 0});
    scene->GetEntityManager().AddComponent<ECSEngine::ScoreComponent>(player, {0, {}, {}});
    scene->GetEntityManager().AddComponent<ECSEngine::CollisionComponent>(player, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ECSEngine::Rect{ECSEngine::Point2D(34.f, 78.f), 62.f, 50.f}, ECSEngine::Rect{ECSEngine::Point2D(32.f, 78.f), 64.f, 50.f}});
    ECSEngine::SpriteID playerSprite = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(0, 0));
    scene->GetEntityManager().AddComponent<ECSEngine::SpriteComponent>(player, {playerSprite,ECSEngine::Rect{{32.f, 32.f}, 64.f, 64.f},true,2,"main",{4.f, 4.f}});    
    scene->GetEntityManager().AddComponent<ECSEngine::InputComponent>(player, {player});
    scene->GetEntityManager().AddComponent<ECSEngine::CameraShake>(player, {0, {0, 0}});
    scene->GetEntityManager().AddComponent<ECSEngine::TongueComponent>(player, {});
    scene->GetEntityManager().AddComponent<ECSEngine::CameraFollower>(player, {player});
    scene->GetEntityManager().AddComponent<ECSEngine::AnimationComponent>(player, {0, "idle", true, false, 5, 5});

    // register animations
    ECSEngine::SpriteID pIdle0 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(0, 0));
    ECSEngine::SpriteID pIdle1 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(1, 0));
    ECSEngine::SpriteID pIdle2 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(3, 0));
    ECSEngine::SpriteID pIdle3 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(7, 0));
    ECSEngine::SpriteID pIdle4 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(7, 0));
    ECSEngine::Animation pIdle{pIdle0, pIdle1, pIdle2, pIdle3, pIdle4, pIdle3, pIdle2, pIdle1};
    engine.GetSpriteManager().RegisterAnimation("idle", pIdle);

    ECSEngine::SpriteID pWalkR0 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(11, 1));
    ECSEngine::SpriteID pWalkR1 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(12, 1));
    ECSEngine::SpriteID pWalkR2 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(13, 1));
    ECSEngine::SpriteID pWalkR3 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(14, 1));
    ECSEngine::SpriteID pWalkR4 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(15, 1));
    ECSEngine::Animation pWalkR{pWalkR0, pWalkR1, pWalkR2, pWalkR3, pWalkR4};
    engine.GetSpriteManager().RegisterAnimation("walkR", pWalkR);

    ECSEngine::SpriteID pWalkL0 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(11, 7));
    ECSEngine::SpriteID pWalkL1 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(12, 7));
    ECSEngine::SpriteID pWalkL2 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(13, 7));
    ECSEngine::SpriteID pWalkL3 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(14, 7));
    ECSEngine::SpriteID pWalkL4 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(15, 7));
    ECSEngine::Animation pWalkL{pWalkL0, pWalkL1, pWalkL2, pWalkL3, pWalkL4};
    engine.GetSpriteManager().RegisterAnimation("walkL", pWalkL);

    ECSEngine::SpriteID pJumpR0 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(7, 1));
    ECSEngine::SpriteID pJumpR1 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(8, 1));
    ECSEngine::SpriteID pJumpR2 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(9, 1));
    ECSEngine::SpriteID pJumpR3 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(10, 1));
    ECSEngine::Animation pJumpR{pJumpR0, pJumpR1, pJumpR2, pJumpR3};
    ECSEngine::Animation pJumpRPeak{pJumpR3};
    engine.GetSpriteManager().RegisterAnimation("jumpR", pJumpR);
    engine.GetSpriteManager().RegisterAnimation("jumpRp", pJumpRPeak);

    ECSEngine::SpriteID pJumpL0 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(7, 7));
    ECSEngine::SpriteID pJumpL1 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(8, 7));
    ECSEngine::SpriteID pJumpL2 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(9, 7));
    ECSEngine::SpriteID pJumpL3 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(10, 7));
    ECSEngine::Animation pJumpL{pJumpL0, pJumpL1, pJumpL2, pJumpL3};
    ECSEngine::Animation pJumpLPeak{pJumpL3};
    engine.GetSpriteManager().RegisterAnimation("jumpL", pJumpL);
    engine.GetSpriteManager().RegisterAnimation("jumpLp", pJumpLPeak);

    ECSEngine::SpriteID pJumpN0 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(7, 0));
    ECSEngine::SpriteID pJumpN1 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(8, 0));
    ECSEngine::SpriteID pJumpN2 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(9, 0));
    ECSEngine::SpriteID pJumpN3 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(10, 0));
    ECSEngine::Animation pJumpN{pJumpN0, pJumpN1, pJumpN2, pJumpN3};
    ECSEngine::Animation pJumpNPeak{pJumpN3};
    engine.GetSpriteManager().RegisterAnimation("jumpN", pJumpN);
    engine.GetSpriteManager().RegisterAnimation("jumpNp", pJumpNPeak);

    ECSEngine::SpriteID pPullN = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(1, 8));
    ECSEngine::Animation pPullNAnim{pPullN};
    engine.GetSpriteManager().RegisterAnimation("pullN", pPullNAnim);

    ECSEngine::SpriteID pPullR = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(1, 9));
    ECSEngine::Animation pPullRAnim{pPullR};
    engine.GetSpriteManager().RegisterAnimation("pullR", pPullRAnim);

    ECSEngine::SpriteID pPullL = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(1, 15));
    ECSEngine::Animation pPullLAnim{pPullL};
    engine.GetSpriteManager().RegisterAnimation("pullL", pPullLAnim);

    // Setup score component
    ECSEngine::ScoreComponent& score = scene->GetEntityManager().GetComponent<ECSEngine::ScoreComponent>(player);
    ECSEngine::Point2D start(832.f, 832.f);
    for (int i = 0; i < 10; i++) {
        ECSEngine::Rect r{start, 64, 64};
        r.topLeft = r.topLeft - ECSEngine::Point2D(0.f, i * 64.f);
        score.digitTextureID[i] = engine.GetSpriteManager().RegisterTexture(gResourcePath + "spritesheet-tiles-default.png", r);
    }

    for (int i = 0; i<3; i++){
        ECSEngine::EntityID digit = scene->GetEntityManager().CreateEntity("digit");
        scene->GetEntityManager().AddComponent<ECSEngine::LocationComponent>(digit, {{10+(i*64), 10}});
        scene->GetEntityManager().AddComponent<ECSEngine::SpriteComponent>(digit, {score.digitTextureID[0], ECSEngine::Rect{{0.f, 0.f}, 64.f, 64.f}, false, 127, "main"});
        score.digitID[i] = digit;

    }
    

    // Setup Camera
    auto windowSize = engine.GetWindowManager().GetWindow()->getSize();
    float width = static_cast<float>(windowSize.x);
    float height = static_cast<float>(windowSize.y);
    ECSEngine::EntityID camera = scene->GetEntityManager().CreateEntity("camera");
    // ECSEngine::Rect hardRect{{width*0.1f, 0.f}, width*0.8f, height};
    // ECSEngine::Rect softRect{{width*0.3f, 0.f}, width*0.4f, height};
    ECSEngine::Rect hardRect{{0.f, height * 0.1f},width,height * 0.8f};
    ECSEngine::Rect softRect{{0.f, height * 0.45f},width,height * 0.3f};
    scene->GetEntityManager().AddComponent<ECSEngine::CameraComponent>(camera, {{playerPos.x, playerPos.y - 128}, 1, hardRect, softRect, 0.1f});
    scene->GetEntityManager().AddComponent<ECSEngine::CameraFollower>(camera, {player});

    // Add all systems
    
    auto& sm = scene->GetSystemManager();
    sm.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::GravitySystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::TongueSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ScoreSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpawnSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::TongueRenderSystem<COMPONENTS>>());
    
    engine.Run();
    return 0;
}

// #include <fstream>
// #include <regex>

// #include "CameraSystem.h"
// #include "CollisionComponent.h"
// #include "CollisionLateSystem.h"
// #include "CollisionSystem.h"
// #include "ECSEngine.h"
// #include "EntityManager.h"
// #include "GravitySystem.h"
// #include "InputComponent.h"
// #include "InputSystem.h"
// #include "LocationComponent.h"
// #include "MathUtil.h"
// #include "MovementSystem.h"
// #include "ScoreComponent.h"
// #include "ScoreSystem.h"
// #include "SpawnComponent.h"
// #include "SpawnSystem.h"
// #include "SpriteComponent.h"
// #include "SpriteManager.h"
// #include "SpriteSystem.h"
// #include "scene.h"
// #include "TongueComponent.h"
// #include "TongueSystem.h"
// #include "TongueRenderSystem.h"

// std::string gResourcePath = "assets/";
// #define COMPONENTS                                                                             \
//     ECSEngine::LocationComponent, ECSEngine::MovementComponent, ECSEngine::CollisionComponent, \
//         ECSEngine::SpriteComponent, ECSEngine::SpawnComponent, ECSEngine::CameraComponent,     \
//         ECSEngine::CameraFollower, ECSEngine::InputComponent, ECSEngine::GravityComponent,     \
//         ECSEngine::CameraShake, ECSEngine::ScoreComponent, ECSEngine::RespawnComponent, ECSEngine::TongueComponent, ECSEngine::AnimationComponent
// using Engine = ECSEngine::ECSEngine<COMPONENTS>;

// void LoadMap(ECSEngine::EngineView<COMPONENTS>& engine,ECSEngine::SceneView<COMPONENTS>* scene,const std::string& path,const std::string& file,int layer = 2) {
//     std::ifstream map(path + file);
//     std::string line;
//     std::smatch m;

//     const std::regex dict("dictionary (\\d)");
//     if (!map.is_open()) {
//         std::cerr << "Cannot open: " << path + file << std::endl;
//         return;
//     }

//     if (!std::getline(map, line) || !std::regex_match(line, m, dict)) {
//         std::cerr << "Invalid map header: " << file << std::endl;
//         return;
//     }
//     int type = std::stoi(m[1].str());
//     // get char-tile maps
//     // tile line is of the form:
//     // [char] [filename] [spritesheet top-left x] [spritesheet top-left y] [spritesheet width] [spritesheet height]
//     // if dict type is 2, then also has
//     // [bounding box top-left x] [bounding box top-left y] [bounding box width] [bounding box height]
//     std::unordered_map<char, ECSEngine::SpriteComponent> tiles;
//     std::unordered_map<char, ECSEngine::Rect> tileBB;
//     std::regex tile;
//     if (type == 1) {
//         tile = std::regex("(.) ([^ ]*) (\\d*) (\\d*) (\\d*) (\\d*)");
//     } else {
//         tile = std::regex("(.) ([^ ]+) (\\d+) (\\d+) (\\d+) (\\d+) (-?\\d+) (-?\\d+) (\\d+) (\\d+)");
//     }
//     std::getline(map, line);
    

//     while (std::regex_match(line, m, tile)) {
//         std::string tileChar = m[1].str();
//         std::string filename = m[2].str();
//         int tlx = std::stoi(m[3].str());
//         int tly = std::stoi(m[4].str());
//         int w = std::stoi(m[5].str());
//         int h = std::stoi(m[6].str());
//         ECSEngine::Rect sBounds{{tlx, tly}, static_cast<float>(w), static_cast<float>(h)};
//         ECSEngine::SpriteID sId = engine.GetSpriteManager().RegisterTexture(path + filename, sBounds);
//         tiles[tileChar[0]] = {sId, ECSEngine::Rect{{0.f, 0.f}, static_cast<float>(w), static_cast<float>(h)}, true, layer};

//         if (type == 2) {
//             int bbx = std::stoi(m[7].str());
//             int bby = std::stoi(m[8].str());
//             int bbw = std::stoi(m[9].str());
//             int bbh = std::stoi(m[10].str());
//             ECSEngine::Rect bb{{bbx, bby}, static_cast<float>(bbw), static_cast<float>(bbh)};
//             tileBB[tileChar[0]] = bb;
//         }
//         std::getline(map, line);
//     }

//     // size is in tiles
    
//     const std::regex mapDim("map origin (-?\\d+) (-?\\d+) tile (\\d+) (\\d+) size (\\d+) (\\d+)"); //const std::regex mapDim("map origin (\\d*) (\\d*) tile (\\d*) (\\d*) size (\\d*) (\\d*)");
//     if (!std::regex_match(line, m, mapDim)) {
//         std::cout << "Failed to parse map dimensions: [" << line << "]" << std::endl;
//         return;
//     }
    
//     int ox = std::stoi(m[1].str());
//     int oy = std::stoi(m[2].str());
//     int tw = std::stoi(m[3].str());
//     int th = std::stoi(m[4].str());
//     int mw = std::stoi(m[5].str());
//     int mh = std::stoi(m[6].str());
//     ECSEngine::Point2D origin(ox, oy);
//     ECSEngine::Point2D tileSize(tw, th);
//     ECSEngine::SpriteID star = engine.GetSpriteManager().RegisterTexture(path + "spritesheet-tiles-default.png", {{640.f, 320.f}, 64.f, 64.f});

//     std::getline(map, line);
//     for (int row = 0; row < mh; row++) {
//         for (int col = 0; col < mw; col++) {
//             char cTile = line[col];
//             if (tiles.find(cTile)==tiles.end()){
//                 continue;
//             }
//             ECSEngine::EntityID eTile = scene->GetEntityManager().CreateEntity(std::string("tile ") + cTile);
//             ECSEngine::Point2D pos(origin.x+col*tileSize.x, origin.y+row*tileSize.y); //= origin + tileSize * ECSEngine::Point2D{row, col};
//             scene->GetEntityManager().AddComponent<ECSEngine::LocationComponent>(eTile, {pos});
//             scene->GetEntityManager().AddComponent<ECSEngine::SpriteComponent>(eTile, tiles[cTile]);

//             if (type == 2) {
//                 uint8_t dmg = cTile == 'x' ? 1 : 0;
//                 ECSEngine::CollisionComponent coll{1, dmg, 0, 0, 0, 0, 0, 0, 0, 0, tileBB[cTile], tileBB[cTile]};
//                 scene->GetEntityManager().AddComponent<ECSEngine::CollisionComponent>(eTile, coll);
//             }
//             if (cTile == 'S') {
//                 // this is a spawner
//                 ECSEngine::SpawnComponent sp{eTile, "Star", star, 120, 60, 10};
//                 scene->GetEntityManager().AddComponent<ECSEngine::SpawnComponent>(eTile, sp);
//             }
//         }

//         std::getline(map, line);
//     }
// }

// void CreateGameplayScene(ECSEngine::EngineView<COMPONENTS>& engine, ECSEngine::SceneView<COMPONENTS>* scene) {
//     // Load shaders
//     scene->GetShaderManager().RegisterShader(gResourcePath + "default.frag", "main");

//     // Load maps
//     LoadMap(engine, scene, gResourcePath, "forest_far.map", -1);
//     LoadMap(engine, scene, gResourcePath, "forest_middle.map", 0);
//     LoadMap(engine, scene, gResourcePath, "forest_near.map", 1);
//     LoadMap(engine, scene, gResourcePath, "frog_world.map", 2);

//     // Place player
//     ECSEngine::Rect frogBox{{0.f, 0.f}, 32.f, 32.f};
//     auto frogTile = [frogBox](int row, int col) { return frogBox + ECSEngine::Point2D(32 * row, 32 * col); };
//     ECSEngine::Point2D playerPos(480.f, 512.f);
//     ECSEngine::EntityID player = scene->GetEntityManager().CreateEntity("player");
//     scene->GetEntityManager().AddComponent<ECSEngine::LocationComponent>(player, {playerPos});
//     scene->GetEntityManager().AddComponent<ECSEngine::RespawnComponent>(player, {playerPos});
//     scene->GetEntityManager().AddComponent<ECSEngine::MovementComponent>(player, {{0, 0}});
//     scene->GetEntityManager().AddComponent<ECSEngine::GravityComponent>(player, {{0.f, 1.5f}, 0});
//     scene->GetEntityManager().AddComponent<ECSEngine::ScoreComponent>(player, {0, {}, {}});
//     scene->GetEntityManager().AddComponent<ECSEngine::CollisionComponent>(player, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ECSEngine::Rect{ECSEngine::Point2D(34.f, 78.f), 62.f, 50.f}, ECSEngine::Rect{ECSEngine::Point2D(32.f, 78.f), 64.f, 50.f}});
//     ECSEngine::SpriteID playerSprite = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(0, 0));
//     scene->GetEntityManager().AddComponent<ECSEngine::SpriteComponent>(player, {playerSprite,ECSEngine::Rect{{32.f, 32.f}, 64.f, 64.f},true,2,"main",{4.f, 4.f}});    
//     scene->GetEntityManager().AddComponent<ECSEngine::InputComponent>(player, {player});
//     scene->GetEntityManager().AddComponent<ECSEngine::CameraShake>(player, {0, {0, 0}});
//     scene->GetEntityManager().AddComponent<ECSEngine::TongueComponent>(player, {});
//     scene->GetEntityManager().AddComponent<ECSEngine::CameraFollower>(player, {player});
//     scene->GetEntityManager().AddComponent<ECSEngine::AnimationComponent>(player, {0, "idle", true, false, 5, 5});

//     // register animations
//     ECSEngine::SpriteID pIdle0 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(0, 0));
//     ECSEngine::SpriteID pIdle1 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(1, 0));
//     ECSEngine::SpriteID pIdle2 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(3, 0));
//     ECSEngine::SpriteID pIdle3 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(7, 0));
//     ECSEngine::SpriteID pIdle4 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(7, 0));
//     ECSEngine::Animation pIdle{pIdle0, pIdle1, pIdle2, pIdle3, pIdle4, pIdle3, pIdle2, pIdle1};
//     engine.GetSpriteManager().RegisterAnimation("idle", pIdle);

//     ECSEngine::SpriteID pWalkR0 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(11, 1));
//     ECSEngine::SpriteID pWalkR1 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(12, 1));
//     ECSEngine::SpriteID pWalkR2 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(13, 1));
//     ECSEngine::SpriteID pWalkR3 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(14, 1));
//     ECSEngine::SpriteID pWalkR4 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(15, 1));
//     ECSEngine::Animation pWalkR{pWalkR0, pWalkR1, pWalkR2, pWalkR3, pWalkR4};
//     engine.GetSpriteManager().RegisterAnimation("walkR", pWalkR);

//     ECSEngine::SpriteID pWalkL0 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(11, 7));
//     ECSEngine::SpriteID pWalkL1 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(12, 7));
//     ECSEngine::SpriteID pWalkL2 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(13, 7));
//     ECSEngine::SpriteID pWalkL3 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(14, 7));
//     ECSEngine::SpriteID pWalkL4 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(15, 7));
//     ECSEngine::Animation pWalkL{pWalkL0, pWalkL1, pWalkL2, pWalkL3, pWalkL4};
//     engine.GetSpriteManager().RegisterAnimation("walkL", pWalkL);

//     ECSEngine::SpriteID pJumpR0 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(7, 1));
//     ECSEngine::SpriteID pJumpR1 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(8, 1));
//     ECSEngine::SpriteID pJumpR2 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(9, 1));
//     ECSEngine::SpriteID pJumpR3 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(10, 1));
//     ECSEngine::Animation pJumpR{pJumpR0, pJumpR1, pJumpR2, pJumpR3};
//     ECSEngine::Animation pJumpRPeak{pJumpR3};
//     engine.GetSpriteManager().RegisterAnimation("jumpR", pJumpR);
//     engine.GetSpriteManager().RegisterAnimation("jumpRp", pJumpRPeak);

//     ECSEngine::SpriteID pJumpL0 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(7, 7));
//     ECSEngine::SpriteID pJumpL1 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(8, 7));
//     ECSEngine::SpriteID pJumpL2 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(9, 7));
//     ECSEngine::SpriteID pJumpL3 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(10, 7));
//     ECSEngine::Animation pJumpL{pJumpL0, pJumpL1, pJumpL2, pJumpL3};
//     ECSEngine::Animation pJumpLPeak{pJumpL3};
//     engine.GetSpriteManager().RegisterAnimation("jumpL", pJumpL);
//     engine.GetSpriteManager().RegisterAnimation("jumpLp", pJumpLPeak);

//     ECSEngine::SpriteID pJumpN0 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(7, 0));
//     ECSEngine::SpriteID pJumpN1 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(8, 0));
//     ECSEngine::SpriteID pJumpN2 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(9, 0));
//     ECSEngine::SpriteID pJumpN3 = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(10, 0));
//     ECSEngine::Animation pJumpN{pJumpN0, pJumpN1, pJumpN2, pJumpN3};
//     ECSEngine::Animation pJumpNPeak{pJumpN3};
//     engine.GetSpriteManager().RegisterAnimation("jumpN", pJumpN);
//     engine.GetSpriteManager().RegisterAnimation("jumpNp", pJumpNPeak);

//     ECSEngine::SpriteID pPullN = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(1, 8));
//     ECSEngine::Animation pPullNAnim{pPullN};
//     engine.GetSpriteManager().RegisterAnimation("pullN", pPullNAnim);

//     ECSEngine::SpriteID pPullR = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(1, 9));
//     ECSEngine::Animation pPullRAnim{pPullR};
//     engine.GetSpriteManager().RegisterAnimation("pullR", pPullRAnim);

//     ECSEngine::SpriteID pPullL = engine.GetSpriteManager().RegisterTexture(gResourcePath + "frog_spritesheets/frog_green_spritesheet.png", frogTile(1, 15));
//     ECSEngine::Animation pPullLAnim{pPullL};
//     engine.GetSpriteManager().RegisterAnimation("pullL", pPullLAnim);

//     // Setup score component
//     ECSEngine::ScoreComponent& score = scene->GetEntityManager().GetComponent<ECSEngine::ScoreComponent>(player);
//     ECSEngine::Point2D start(832.f, 832.f);
//     for (int i = 0; i < 10; i++) {
//         ECSEngine::Rect r{start, 64, 64};
//         r.topLeft = r.topLeft - ECSEngine::Point2D(0.f, i * 64.f);
//         score.digitTextureID[i] = engine.GetSpriteManager().RegisterTexture(gResourcePath + "spritesheet-tiles-default.png", r);
//     }

//     for (int i = 0; i<3; i++){
//         ECSEngine::EntityID digit = scene->GetEntityManager().CreateEntity("digit");
//         scene->GetEntityManager().AddComponent<ECSEngine::LocationComponent>(digit, {{10+(i*64), 10}});
//         scene->GetEntityManager().AddComponent<ECSEngine::SpriteComponent>(digit, {score.digitTextureID[0], ECSEngine::Rect{{0.f, 0.f}, 64.f, 64.f}, false, 127, "main"});
//         score.digitID[i] = digit;

//     }
    

//     // Setup Camera
//     auto windowSize = engine.GetWindowManager().GetWindow()->getSize();
//     float width = static_cast<float>(windowSize.x);
//     float height = static_cast<float>(windowSize.y);
//     ECSEngine::EntityID camera = scene->GetEntityManager().CreateEntity("camera");
//     // ECSEngine::Rect hardRect{{width*0.1f, 0.f}, width*0.8f, height};
//     // ECSEngine::Rect softRect{{width*0.3f, 0.f}, width*0.4f, height};
//     ECSEngine::Rect hardRect{{0.f, height * 0.1f},width,height * 0.8f};
//     ECSEngine::Rect softRect{{0.f, height * 0.45f},width,height * 0.3f};
//     scene->GetEntityManager().AddComponent<ECSEngine::CameraComponent>(camera, {{playerPos.x, playerPos.y - 128}, 1, hardRect, softRect, 0.1f});
//     scene->GetEntityManager().AddComponent<ECSEngine::CameraFollower>(camera, {player});

//     // Add all systems
    
//     auto& sm = scene->GetSystemManager();
//     sm.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());
//     sm.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
//     sm.AddSystem(std::make_unique<ECSEngine::GravitySystem<COMPONENTS>>());
//     sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
//     sm.AddSystem(std::make_unique<ECSEngine::TongueSystem<COMPONENTS>>());
//     sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>());
//     sm.AddSystem(std::make_unique<ECSEngine::ScoreSystem<COMPONENTS>>());
//     sm.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());
//     sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
//     sm.AddSystem(std::make_unique<ECSEngine::SpawnSystem<COMPONENTS>>());
//     sm.AddSystem(std::make_unique<ECSEngine::TongueRenderSystem<COMPONENTS>>());
    
// }

// void CreatePauseScene(ECSEngine::EngineView<COMPONENTS>& engine, ECSEngine::SceneView<COMPONENTS>* scene) {
//     scene->GetShaderManager().RegisterShader(gResourcePath + "default.frag", "main");
//     ECSEngine::EntityID pauseText = scene->GetEntityManager().CreateEntity("pauseText");
//     scene->GetEntityManager().AddComponent<ECSEngine::LocationComponent>(pauseText, {{512.f, 384.f}});

//     ECSEngine::SpriteID resumeButton = engine.GetSpriteManager().RegisterTexture(gResourcePath + "resume_button.png", {{0.f, 0.f}, 256.f, 64.f});
//     }

// int main(int argc, char* argv[]) {
//     if (argc >= 3 && argv[1] == std::string("-path")) {
//         gResourcePath = argv[2];
//     }
//     std::cout << "Usage: " << argv[0] << " [-path resource_path]\n";
//     std::cout << "Using resource path: " << gResourcePath << "\n";

//     // Engine test code
//     Engine engine(1024, 768, "Test Engine");

//     // Load sounds
//     engine.GetSoundManager().RegisterSound(gResourcePath + "footstep_grass_003.ogg", "land");
//     engine.GetSoundManager().RegisterSound(gResourcePath + "footstep_snow_001.ogg", "wall");
//     engine.GetSoundManager().RegisterSound(gResourcePath + "sfx_gem.ogg", "sget");
//     engine.GetSoundManager().RegisterSound(gResourcePath + "sfx_jump.ogg", "jump");

//     auto scene = engine.MakeScene();
//     CreateGameplayScene(engine, scene.get());
//     engine.AddScene(scene);
//     scene->GetWindowManager().GetWindow()->setFramerateLimit(60);
//     scene->GetWindowManager().SetWorldCenter({0.f, 384.f});

//     engine.Run();
//     return 0;
// }
