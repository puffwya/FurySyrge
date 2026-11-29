#include "BitmapFont.h"
#include <iostream>
#include "../third_party/stb_image_wrapper.h"
#include "../Utils/PathUtils.h"

// ---------------------------------------------------------------------------
// Glyph layout for Assets/Font/pixelFont.png
// Atlas grid: 18 columns x 7 rows of 16x24 cells (288x168 px).
// Each entry below is "row: glyphs left-to-right" (space = blank cell).
//
// row0: space ! " # $ % & ' ( ) X(math) + , - . / 0 1
// row1: 2 3 4 5 7 8 9 : ; < = > ? @ A B C D
// row2: E F G H I J K L M N O P Q R S T U V
// row3: W X Y Z [ \ ] ^ _ ' a b c d e f g h
// row4: i j k l m n o p q r s t u v w x y z
// row5: { ;(alt) } ~ ^(triangle) | 6 (11 blanks)
// row6: (2 blanks) _ (alt) " (alt) (14 blanks)
//
// Most ASCII glyphs map to their standard position; a few (6, and the
// alternates at indices 10, 91, 94, 110, 111) are stored off-position.
// glyphIndex[c] gives the cell index for ASCII char c (or -1 if absent).
// ---------------------------------------------------------------------------
static const int GLYPH_INDEX[128] = {
    // 32..47
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, -1, 11, 12, 13, 14, 15,
    // 48..63  ('0'..'9' ':'..'?')
    16, 17, 18, 19, 20, 21, 96, 22, 23, 24, 25, 26, 27, 28, 29, 30,
    // 64..79  ('@'..'O')
    31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46,
    // 80..95  ('P'..'_' )
    47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62,
    // 96..111 ('`'..'o')
    -1, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78,
    // 112..127 ('p'..DEL)
    79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 95, 92, 93, -1,
};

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
    int rows = texH_ / cellH_;
    for (char c : text) {
        if (c == '\n') {
            cx = x;
            cy += cellH_ * scale;
            continue;
        }
        unsigned char uc = (unsigned char)c;
        int idx = (uc >= 32 && uc < 128) ? GLYPH_INDEX[uc - 32] : -1;
        if (idx < 0) {
            // Unknown/missing glyph -> advance as a space.
            cx += cellW_ * scale;
            continue;
        }
        int col = idx % cols_;
        int row = idx / cols_;
        if (row >= rows) {
            cx += cellW_ * scale;
            continue;
        }
        SDL_Rect src{ col * cellW_, row * cellH_, cellW_, cellH_ };
        SDL_Rect dst{ cx, cy, cellW_ * scale, cellH_ * scale };
        SDL_RenderCopy(renderer, atlas_, &src, &dst);
        cx += cellW_ * scale;
    }
}