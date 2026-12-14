#pragma once

// A fake TFT_eSPI sprite for the host tests: a real 16-bit buffer, and a drawPixel that
// stores colours byte-swapped or not (TFT_eSprite::swaps), so RGBroboFace's sprite path
// can be checked against both byte orders.
#include <stdint.h>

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
    void *getPointer() { return buf; }
    int width() { return w; }
    int height() { return h; }
    void drawPixel(int x, int y, uint32_t color)
    {
        uint16_t v = (uint16_t)color;
        if (swaps) v = (uint16_t)((v >> 8) | (v << 8));
        buf[x + y * w] = v;
    }
};
