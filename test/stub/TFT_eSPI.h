#pragma once

// A fake TFT_eSPI sprite for the host tests: a real 16-bit buffer and the drawing calls
// GfxCanvas uses, which store colours byte-swapped or not (TFT_eSprite::swaps), the way a
// real sprite keeps them in the order its display wants. RGBroboFace's sprite path is checked
// against both byte orders. The shapes are drawn with ZGFX, which the tests already have.
#include <stdint.h>
#include <zGFX.h>

struct TFT_eSprite
{
    static inline bool swaps = true;

    uint16_t *buf = nullptr;
    int w = 0, h = 0;

    ~TFT_eSprite() { delete[] buf; }
    void *createSprite(int W, int H)
    {
        w = W;
        h = H;
        buf = new uint16_t[W * H];
        for (int i = 0; i < W * H; i++) buf[i] = 0xA5A5; // junk, like real PSRAM
        return buf;
    }
    bool created() { return buf != nullptr; }
    void *getPointer() { return buf; }
    int16_t width() { return (int16_t)w; }
    int16_t height() { return (int16_t)h; }

    void drawPixel(int32_t x, int32_t y, uint32_t c) { cv().drawPixel(x, y, col(c)); }
    void fillRect(int32_t x, int32_t y, int32_t W, int32_t H, uint32_t c) { cv().fillRect(r(x, y, W, H), col(c)); }
    void fillRoundRect(int32_t x, int32_t y, int32_t W, int32_t H, int32_t rad, uint32_t c) { cv().fillRoundRect(r(x, y, W, H), rad, col(c)); }
    void fillTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t c) { cv().fillTriangle(x0, y0, x1, y1, x2, y2, col(c)); }
    void drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t c) { cv().drawLine(x0, y0, x1, y1, col(c)); }

private:
    zgfx::Canvas cv() { return zgfx::Canvas(buf, (int16_t)w, (int16_t)h); }
    static zgfx::Rect r(int x, int y, int W, int H) { return zgfx::Rect{(int16_t)x, (int16_t)y, (int16_t)W, (int16_t)H}; }
    static uint16_t col(uint32_t c)
    {
        const uint16_t v = (uint16_t)c;
        return swaps ? (uint16_t)((v >> 8) | (v << 8)) : v;
    }
};
