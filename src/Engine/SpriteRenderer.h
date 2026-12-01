#pragma once

#include <vector>
#include "EnemyManager.h"
#include "Player.h"
#include "Map.h"
#include "Lighting.h"

class SpriteRenderer {
public:
    void renderEnemies(
        uint32_t* pixels,
        int screenW,
        int screenH,
        EnemyManager& manager,
        const Player& player,
        float* zBuffer,
        Map& map,
        const std::vector<Lighting::DynamicLight>* dynLights = nullptr
    );
    bool isSpriteOccludedByWall(const Player& player, const Enemy& e, const Map& map);
};

