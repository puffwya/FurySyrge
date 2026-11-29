#pragma once
#include <SDL2/SDL.h>
#include <string>

// Minimal monospace bitmap font renderer.
//
// Expects a single atlas PNG laid out as a grid of equal-sized glyphs:
//   - cells are `cellW x cellH` pixels
//   - `cols` glyphs per row
//   - glyph index for a char c is (c - 32), covering ASCII 32..127
//     (space .. '~'), so 96 glyphs = 6 rows of 16.
//
// Glyphs should be drawn white (or light) on a transparent background so
// SDL_SetTextureColorMod can tint them per draw call.
class BitmapFont {
public:
    BitmapFont();
    ~BitmapFont();

    // Load the atlas. Returns false (and leaves isLoaded()==false) on failure
    // so callers can fall back to their old rendering.
    bool init(SDL_Renderer* renderer, const std::string& path,
              int cellW, int cellH, int cols);

    void destroy();
    bool isLoaded() const { return atlas_ != nullptr; }

    int cellW() const { return cellW_; }
    int cellH() const { return cellH_; }

    // Pixel width/height of `text` at `scale` (1 = native cell size).
    int measureWidth(const std::string& text, int scale) const;
    int lineHeight(int scale) const { return cellH_ * scale; }

    // Draw `text` at (x,y). Supports '\n' for newlines. `color` tints the
    // (white) glyphs. Returns the x advance of the last line drawn.
    void drawText(SDL_Renderer* renderer, const std::string& text,
                  int x, int y, int scale, SDL_Color color);

private:
    SDL_Texture* atlas_ = nullptr;
    int cellW_ = 8;
    int cellH_ = 16;
    int cols_ = 16;
    int texW_ = 0;
    int texH_ = 0;
};