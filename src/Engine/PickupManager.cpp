#include "PickupManager.h"
#include "Player.h"
#include "Map.h"
#include "Projection.h"
#include "Lighting.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include "../third_party/stb_image_wrapper.h"
#include "../Utils/PathUtils.h"

// Helper to load a PNG into a PickupVisual
bool PickupManager::loadPickupFrame(const std::string& path, PickupVisual& out) {
    std::string fullPath = resolvePath(path);
    SDL_Surface* surf = LoadSurfaceFromPNG(fullPath.c_str());
    if (!surf) {
        std::cerr << "Failed to load pickup: " << path << "\n";
        return false;
    }

    SDL_Surface* formatted = SDL_ConvertSurfaceFormat(surf, SDL_PIXELFORMAT_ARGB8888, 0);
    FreeSurface(surf);
    if (!formatted) return false;

    out.w = formatted->w;
    out.h = formatted->h;
    out.pixels.resize(out.w * out.h);
    std::memcpy(out.pixels.data(), formatted->pixels, out.w * out.h * 4);
    FreeSurface(formatted);

    return true;
}

// Load all pickup textures
void PickupManager::loadPickupAssets() {
    PickupVisual health;
    if (!loadPickupFrame("Assets/Pickups/health.png", health))
        std::cerr << "Failed to load health pickup\n";
    pickupsVisuals[{PickupType::Health, WeaponType::None}] = health;

    PickupVisual armor;
    if (!loadPickupFrame("Assets/Pickups/armor.png", armor))
        std::cerr << "Failed to load armor pickup\n";
    pickupsVisuals[{PickupType::Armor, WeaponType::None}] = armor;

    PickupVisual pistolAmmo;
    if (!loadPickupFrame("Assets/Pickups/p_ammo.png", pistolAmmo))
        std::cerr << "Failed to load ammo pickup\n";
    pickupsVisuals[{PickupType::Ammo, WeaponType::Pistol}] = pistolAmmo;

    PickupVisual shotgunAmmo;
    if (!loadPickupFrame("Assets/Pickups/s_ammo.png", shotgunAmmo))
        std::cerr << "Failed to load ammo pickup\n";
    pickupsVisuals[{PickupType::Ammo, WeaponType::Shotgun}] = shotgunAmmo;

    PickupVisual mgAmmo;
    if (!loadPickupFrame("Assets/Pickups/mg_ammo.png", mgAmmo))
        std::cerr << "Failed to load ammo pickup\n";
    pickupsVisuals[{PickupType::Ammo, WeaponType::Mg}] = mgAmmo;

    PickupVisual pistolWeapon;
    if (!loadPickupFrame("Assets/Pickups/p_gun.png", pistolWeapon))
        std::cerr << "Failed to load gun pickup\n";
    pickupsVisuals[{PickupType::Weapon, WeaponType::Pistol}] = pistolWeapon;

    PickupVisual shotgunWeapon;
    if (!loadPickupFrame("Assets/Pickups/s_gun.png", shotgunWeapon))
        std::cerr << "Failed to load gun pickup\n";
    pickupsVisuals[{PickupType::Weapon, WeaponType::Shotgun}] = shotgunWeapon;

    PickupVisual mgWeapon;
    if (!loadPickupFrame("Assets/Pickups/mg_gun.png", mgWeapon))
        std::cerr << "Failed to load gun pickup\n";
    pickupsVisuals[{PickupType::Weapon, WeaponType::Mg}] = mgWeapon;    
}

// Add a pickup to the world
void PickupManager::addPickup(float x, float y, PickupType type, WeaponType id, const Map& map) {
    if (pickups.size() >= MAX_PICKUPS) return;

    Pickup p;
    p.x = x;
    p.y = y;
    p.z = map.get(int(x), int(y)).height;  // rest on the tile's floor
    p.type = type;
    p.id = id;
    p.active = true;
    p.visual = &pickupsVisuals.at({ type, id });

    pickups.push_back(p);
}

// Render pickups in world space
void PickupManager::renderPickups(
    uint32_t* pixels,
    int screenW,
    int screenH,
    const Player& player,
    float* zBuffer,
    Map& map,
    const std::vector<Lighting::DynamicLight>* dynLights
) {
    struct DrawInfo {
        Pickup* pickup;
        float dist;
    };

    DrawInfo drawList[MAX_PICKUPS];
    int count = 0;

    // Collect active pickups and compute distance to player
    for (Pickup& p : pickups) {
        if (!p.active) continue;
        float dx = p.x - player.x;
        float dy = p.y - player.y;
        float distSq = dx*dx + dy*dy;
        drawList[count++] = { &p, distSq };
    }

    if (count == 0) return;

    // Sort back-to-front
    std::sort(drawList, drawList + count,
        [](const DrawInfo& a, const DrawInfo& b) { return a.dist > b.dist; }
    );

    // Camera vectors - must match the world projection (see Projection.h)
    float dirX = std::cos(player.angle);
    float dirY = std::sin(player.angle);
    float planeX = -dirY * Projection::planeLength();
    float planeY = dirX * Projection::planeLength();
    const float focalY = Projection::focalY(screenH);

    float invDet = 1.0f / (planeX * dirY - dirX * planeY);

    for (int i = 0; i < count; i++) {
        Pickup* p = drawList[i].pickup;
        PickupVisual& v = *p->visual;

        // Compute relative position in world plane (ignore z for horizontal projection)
        float dx = p->x - player.x;
        float dy = p->y - player.y;

        // Transform to camera space
        float transformX = invDet * ( dirY * dx - dirX * dy );
        float transformY = invDet * (-planeY * dx + planeX * dy );

        if (transformY <= 0.05f) continue; // behind camera

        const int ptx = std::clamp(int(p->x), 0, Map::SIZE - 1);
        const int pty = std::clamp(int(p->y), 0, Map::SIZE - 1);
        float pickupLight = Lighting::sampleLight(map.get(ptx, pty).light, transformY);
        if (dynLights && !dynLights->empty()) {
            pickupLight = Lighting::clamp01(pickupLight + Lighting::dynamicLightAt(p->x, p->y, p->z + 0.125f, dynLights->data(), (int)dynLights->size()));
        }

        // Screen X position
        int screenX = int((screenW / 2.0f) * (1 + transformX / transformY));

        // Vertical scaling
        float pickupHeight = 0.25f; // world units
        int spriteH = std::max(1, int(focalY / transformY * pickupHeight));
        int spriteW = std::max(1, int(spriteH * (float(v.w) / float(v.h)))); // preserve aspect ratio

        // Vertical position (z offset)
        float pickupBottom = p->z - player.z;
        float pickupTop = p->z + pickupHeight - player.z;

        // Horizon carries the pitch shear so pickups line up with floors
        const float horizon = Projection::horizonY(screenH, player.pitch);
        int drawStartY = int(horizon - pickupTop / transformY * focalY);
        int drawEndY = int(horizon - pickupBottom / transformY * focalY);
        int drawStartX = screenX - spriteW / 2;
        int drawEndX = drawStartX + spriteW;

        // Texcoords use the UNCLAMPED span: deriving them from the
        // screen-clamped range made pickups squash to fit the visible
        // area as they crossed an edge instead of being cropped.
        const int originX = drawStartX;
        const int originY = drawStartY;
        const int fullW = drawEndX - drawStartX;
        const int fullH = drawEndY - drawStartY;

        // Clamp to screen (loop bounds only; ends are exclusive)
        drawStartX = std::max(0, drawStartX);
        drawEndX = std::min(screenW, drawEndX);
        drawStartY = std::max(0, drawStartY);
        drawEndY = std::min(screenH, drawEndY);
        if (drawEndX <= drawStartX || drawEndY <= drawStartY) continue;

        // Draw pixel lambda
        auto drawPixel = [&](int x, int y) {
            int srcX = std::clamp((x - originX) * v.w / fullW, 0, v.w - 1);
            int srcY = std::clamp((y - originY) * v.h / fullH, 0, v.h - 1);
            uint32_t color = v.pixels[srcY * v.w + srcX];
            if ((color >> 24) == 0) return; // skip transparent
            pixels[y * screenW + x] = Lighting::shadeColor(color, pickupLight);
        };

        // Draw with per-pixel z-buffer depth test
        for (int x = drawStartX; x < drawEndX; x++) {
            for (int y = drawStartY; y < drawEndY; y++) {
                if (zBuffer[y * screenW + x] >= transformY) {
                    drawPixel(x, y);
                }
            }
        }
    }
}

void PickupManager::applyPickup(Pickup& p, Player& player, Weapon& weapon, AudioManager& audio) {
    switch (p.type) {
        case PickupType::Health:
            player.health = std::min(player.maxHealth, player.health + 50);
            audio.playSFX("heal_pickup");
            break;

        case PickupType::Armor:
            player.armor = std::min(player.maxArmor, player.armor + 25);
            audio.playSFX("armor_pickup");
            break;

        case PickupType::Ammo:
            // p.id stores the WeaponType if pickup is weapon or ammo
            switch (static_cast<WeaponType>(p.id)) {
                case WeaponType::Pistol:
                    weapon.pReserveAmmo = std::min(
                        weapon.pReserveAmmo + 8,
                        weapon.pMaxReserve
                    );
                    audio.playSFX("ammo_pickup");
                    break;

                case WeaponType::Shotgun:
                    weapon.sReserveAmmo = std::min(
                        weapon.sReserveAmmo + 4,
                        weapon.sMaxReserve
                    );
                    audio.playSFX("ammo_pickup");
                    break;

                case WeaponType::Mg:
                    weapon.mgReserveAmmo = std::min(
                        weapon.mgReserveAmmo + 30,
                        weapon.mgMaxReserve
                    );
                    audio.playSFX("ammo_pickup"); 
                    break;

                default:
                    break;
            }
            break;

        case PickupType::Weapon:
            // p.id can store the WeaponType to give
            player.giveItem(static_cast<ItemType>(p.id));
            audio.playSFX("gun_pickup");
            break;
    }

    // Mark pickup as collected
    p.active = false;
}

void PickupManager::update(Player& player, float deltaTime, Weapon& weapon, AudioManager& audio) {
    const float PICKUP_RADIUS = 0.5f; // distance at which player collects the pickup

    for (Pickup& p : pickups) {
        if (!p.active) continue;

        // Compute distance to player in 2D (ignore height for pickup collection)
        float dx = p.x - player.x;
        float dy = p.y - player.y;
        float distSq = dx*dx + dy*dy;

        if (distSq <= PICKUP_RADIUS * PICKUP_RADIUS) {
            // Player is close enough — apply pickup effect
            applyPickup(p, player, weapon, audio);
        }
    }

    // Optional cleanup: remove collected pickups
    pickups.erase(
        std::remove_if(pickups.begin(), pickups.end(),
            [](const Pickup& p) { return !p.active; }),
        pickups.end()
    );
}
