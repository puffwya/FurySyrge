#include "PauseMenu.h"
#include <iostream>
#include "../third_party/stb_image_wrapper.h"
#include "../Utils/PathUtils.h"

// Texture Loader helper
SDL_Texture* PauseMenu::loadTexture(SDL_Renderer* renderer, const std::string& path)
{
    std::string fullPath = resolvePath(path);
    SDL_Surface* surface = LoadSurfaceFromPNG(fullPath.c_str());
    if (!surface) {
        std::cerr << "Failed to load: " << path << "\n";
        return nullptr;
    }

    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (!texture)
        std::cerr << "Failed to create texture from: " << path << "\n";

    SDL_FreeSurface(surface);
    return texture;
}

// Init
bool PauseMenu::init(SDL_Renderer* renderer, int w, int h)
{
    screenW = w;
    screenH = h;

    const float buttonWidth = screenW * 0.20f;
    const float buttonGap = screenH * 0.08f;

    // Load textures
    mainBgTexture = loadTexture(renderer, "Assets/pixDigit/mainBgPix.png");
    mainLogoFgTexture = loadTexture(renderer, "Assets/pixDigit/main_logo_fg.png");
    mainLogoBgTexture = loadTexture(renderer, "Assets/pixDigit/main_logo_bg.png");
    cursorTexture = loadTexture(renderer, "Assets/pixDigit/cursorPix.png");

    useFont_ = font_.init(renderer, "Assets/Font/pixelFont.png",
                          FONT_CELL_W, FONT_CELL_H, FONT_COLS);

    if (!useFont_) {
        startTexture = loadTexture(renderer, "Assets/pixDigit/startPix.png");
        optionsTexture = loadTexture(renderer, "Assets/pixDigit/optionsPix.png");
        quitTexture = loadTexture(renderer, "Assets/pixDigit/quitPix.png");
    }

    if (!mainLogoFgTexture || !mainLogoBgTexture || !cursorTexture)
        return false;
    if (!useFont_ && (!startTexture || !optionsTexture || !quitTexture))
        return false;

    mainBgRect = { 0, 0, screenW, screenH };

    // Logo
    int texW, texH;
    SDL_QueryTexture(mainLogoFgTexture, nullptr, nullptr, &texW, &texH);
    float logoAspect = static_cast<float>(texH) / texW;

    mainLogoRect.w = static_cast<int>(screenW * 0.40f);
    mainLogoRect.h = static_cast<int>(mainLogoRect.w * logoAspect);
    mainLogoRect.x = (screenW - mainLogoRect.w) / 2;
    mainLogoRect.y = static_cast<int>(screenH * 0.15f);

    // Buttons
    auto setupButton = [&](SDL_Texture* tex, SDL_Rect& rect, int y)
    {
        int wTex, hTex;
        SDL_QueryTexture(tex, nullptr, nullptr, &wTex, &hTex);
        float aspect = static_cast<float>(hTex) / wTex;

        rect.w = static_cast<int>(buttonWidth);
        rect.h = static_cast<int>(rect.w * aspect);
        rect.x = (screenW - rect.w) / 2;
        rect.y = y;
    };

    int startY = static_cast<int>(screenH * 0.45f);

    if (useFont_) {
        int scale = 3;
        int h = font_.lineHeight(scale);
        int gap = buttonGap;
        const char* labels[3] = { "START", "OPTIONS", "QUIT" };
        SDL_Rect* rects[3] = { &startRect, &optionsRect, &quitRect };
        int y = startY;
        for (int i = 0; i < 3; i++) {
            int w = font_.measureWidth(labels[i], scale);
            rects[i]->w = w;
            rects[i]->h = h;
            rects[i]->x = (screenW - w) / 2;
            rects[i]->y = y;
            y += h + gap;
        }
    } else {
        setupButton(startTexture, startRect, startY);
        setupButton(optionsTexture, optionsRect, startRect.y + startRect.h + buttonGap);
        setupButton(quitTexture, quitRect, optionsRect.y + optionsRect.h + buttonGap);
    }

    menuRects[MENU_START] = startRect;
    menuRects[MENU_OPTIONS] = optionsRect;
    menuRects[MENU_QUIT] = quitRect;

    // Cursor
    SDL_QueryTexture(cursorTexture, nullptr, nullptr, &texW, &texH);
    float cursorAspect = static_cast<float>(texH) / texW;

    cursorRect.w = static_cast<int>(screenW * 0.05f);
    cursorRect.h = static_cast<int>(cursorRect.w * cursorAspect);

    updateCursor();

    return true;
}

// Input
void PauseMenu::handleInput(const SDL_Event& e, GameState& gs, bool& running, AudioManager& audio)
{
    if (e.type != SDL_KEYDOWN) return;

    switch (e.key.keysym.sym)
    {
        case SDLK_UP:
            selectedIndex = (selectedIndex - 1 + MENU_COUNT) % MENU_COUNT;
            audio.playSFX("menu_up");
            break;

        case SDLK_DOWN:
            selectedIndex = (selectedIndex + 1) % MENU_COUNT;
            audio.playSFX("menu_up");
            break;

        case SDLK_RETURN:
            activateSelected(gs, running);
            audio.playSFX("menu_enter");
            break;

        default:
            break;
    }

    updateCursor();
}

// Cursor Position
void PauseMenu::updateCursor()
{
    const SDL_Rect& target = menuRects[selectedIndex];

    cursorRect.x = target.x + target.w + 12;
    cursorRect.y = target.y + (target.h / 2) - (cursorRect.h / 2);
}

// Selection Logic
void PauseMenu::activateSelected(GameState& gs, bool& running)
{
    switch (selectedIndex)
    {
        case MENU_START:
            gs = GameState::Playing;
            break;

        case MENU_OPTIONS:
            gs = GameState::MainMenu;
            break;

        case MENU_QUIT:
            gs = GameState::MainMenu;
            running = false;
            break;
    }
}

// Render
void PauseMenu::render(SDL_Renderer* renderer)
{
    // NOTE:
    // We intentionally DO NOT clear or draw background here.
    // Pause menu overlays the current gameplay frame.

    SDL_RenderCopy(renderer, mainLogoFgTexture, nullptr, &mainLogoRect);
    SDL_RenderCopy(renderer, mainLogoBgTexture, nullptr, &mainLogoRect);

    // Button backdrop for readability
    {
        int minX = startRect.x, minY = startRect.y;
        int maxX = startRect.x + startRect.w, maxY = startRect.y + startRect.h;
        auto expand = [&](const SDL_Rect& r) {
            minX = std::min(minX, r.x); minY = std::min(minY, r.y);
            maxX = std::max(maxX, r.x + r.w); maxY = std::max(maxY, r.y + r.h);
        };
        expand(optionsRect); expand(quitRect);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        for (int layer = 0; layer < 4; layer++) {
            int grow = (3 - layer) * 7;
            Uint8 alpha = (Uint8)(55 + layer * 32);
            SDL_Rect r = { minX - 14 - grow, minY - 22 - grow,
                           (maxX - minX) + 28 + grow * 2, (maxY - minY) + 36 + grow * 2 };
            SDL_SetRenderDrawColor(renderer, 45, 45, 52, alpha);
            SDL_RenderFillRect(renderer, &r);
        }
    }

    if (useFont_) {
        int scale = 3;
        SDL_Color white{ 230, 230, 235, 255 };
        const char* labels[3] = { "START", "OPTIONS", "QUIT" };
        SDL_Rect* rects[3] = { &startRect, &optionsRect, &quitRect };
        for (int i = 0; i < 3; i++) {
            font_.drawText(renderer, labels[i], rects[i]->x, rects[i]->y, scale, white);
        }
    } else {
        SDL_RenderCopy(renderer, startTexture, nullptr, &startRect);
        SDL_RenderCopy(renderer, optionsTexture, nullptr, &optionsRect);
        SDL_RenderCopy(renderer, quitTexture, nullptr, &quitRect);
    }

    SDL_RenderCopy(renderer, cursorTexture, nullptr, &cursorRect);
}

// Cleanup
void PauseMenu::shutdown()
{
    SDL_DestroyTexture(mainBgTexture);
    SDL_DestroyTexture(mainLogoFgTexture);
    SDL_DestroyTexture(mainLogoBgTexture);
    SDL_DestroyTexture(startTexture);
    SDL_DestroyTexture(optionsTexture);
    SDL_DestroyTexture(quitTexture);
    SDL_DestroyTexture(cursorTexture);
    font_.destroy();
}

