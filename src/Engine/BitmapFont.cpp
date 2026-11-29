#include "BitmapFont.h"
#include <iostream>
#include "../third_party/stb_image_wrapper.h"
#include "../Utils/PathUtils.h"

BitmapFont::BitmapFont() = default;

BitmapFont::~BitmapFont() { destroy(); }

bool BitmapFont::init(SDL_Renderer* renderer, const std::string& path,
                      int cellW, int cellH, int cols) {
    destroy();

    std::string fullPath = resolvePath(path);
    SDL_Surface* surface = LoadSurfaceFromPNG(fullPath.c_str());
    if (!surface) {
        std::cerr << "BitmapFont: failed to load " << path
                  << " (resolved: " << fullPath << ")\n";
        return false;
    }

    atlas_ = SDL_CreateTextureFromSurface(renderer, surface);
    texW_ = surface->w;
    texH_ = surface->h;
    SDL_FreeSurface(surface);

    if (!atlas_) {
        std::cerr << "BitmapFont: failed to create texture for " << path << "\n";
        return false;
    }

    // Pixel fonts look best with nearest-neighbor scaling.
    SDL_SetTextureBlendMode(atlas_, SDL_BLENDMODE_BLEND);

    cellW_ = (cellW > 0) ? cellW : 8;
    cellH_ = (cellH > 0) ? cellH : 16;
    cols_  = (cols > 0) ? cols : 16;
    if (cols_ * cellW_ > texW_) {
        std::cerr << "BitmapFont: cols*cellW (" << cols_ * cellW_
                  << ") exceeds atlas width (" << texW_ << ")\n";
    }

    return true;
}

void BitmapFont::destroy() {
    if (atlas_) {
        SDL_DestroyTexture(atlas_);
        atlas_ = nullptr;
    }
    texW_ = texH_ = 0;
}

int BitmapFont::measureWidth(const std::string& text, int scale) const {
    if (!isLoaded() || scale <= 0) return 0;
    int maxW = 0, curW = 0;
    for (char c : text) {
        if (c == '\n') {
            if (curW > maxW) maxW = curW;
            curW = 0;
        } else {
            curW += cellW_ * scale;
        }
    }
    if (curW > maxW) maxW = curW;
    return maxW;
}

void BitmapFont::drawText(SDL_Renderer* renderer, const std::string& text,
                          int x, int y, int scale, SDL_Color color) {
    if (!isLoaded() || scale <= 0) return;

    SDL_SetTextureColorMod(atlas_, color.r, color.g, color.b);
    SDL_SetTextureAlphaMod(atlas_, color.a);

    int cx = x;
    int cy = y;
    for (char c : text) {
        if (c == '\n') {
            cx = x;
            cy += cellH_ * scale;
            continue;
        }
        int idx = (int)c - 32; // ASCII 32..127
        if (idx < 0 || idx >= cols_ * (texH_ / cellH_)) {
            // Unknown glyph -> advance as a space.
            cx += cellW_ * scale;
            continue;
        }
        int col = idx % cols_;
        int row = idx / cols_;
        SDL_Rect src{ col * cellW_, row * cellH_, cellW_, cellH_ };
        SDL_Rect dst{ cx, cy, cellW_ * scale, cellH_ * scale };
        SDL_RenderCopy(renderer, atlas_, &src, &dst);
        cx += cellW_ * scale;
    }
}