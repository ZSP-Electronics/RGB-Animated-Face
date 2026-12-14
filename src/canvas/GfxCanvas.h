#ifndef GFX_CANVAS_H
#define GFX_CANVAS_H

// FaceCanvas for any graphics library with Adafruit_GFX-style calls:
// fillRect, fillRoundRect and drawLine (polygons use FaceCanvas' own scanline fill). That
// covers TFT_eSPI and TFT_eSprite, Adafruit_GFX displays and GFXcanvas16, Arduino_GFX and
// LovyanGFX.
//
//   TFT_eSprite spr(&tft);
//   GfxCanvas<TFT_eSprite> canvas(spr);
//   face.render(canvas);
//
// clear() fills the whole target by default. To repaint only part of it (one dirty rect from
// takeDirty(), say), setArea() first. The library has no clip, so shapes still draw whole;
// render every dirty rect of a frame and the result is the same.
//
// Header-only: include it from the sketch, next to the graphics library it wraps.

#include "FaceCanvas.h"

template <class Gfx>
class GfxCanvas : public FaceCanvas {
public:
  explicit GfxCanvas(Gfx &gfx) : _gfx(gfx), _area{0, 0, (int16_t)gfx.width(), (int16_t)gfx.height()} {}
  GfxCanvas(Gfx &gfx, const FaceRect &area) : _gfx(gfx), _area(area) {}

  void setArea(const FaceRect &area) { _area = area; }
  const FaceRect &area() const { return _area; }

  void clear(uint16_t color) override {
    if (!_area.empty()) _gfx.fillRect(_area.x, _area.y, _area.w, _area.h, color);
  }
  void fillRoundRect(int x, int y, int w, int h, int r, uint16_t color) override {
    if (r > 0) _gfx.fillRoundRect(x, y, w, h, r, color);
    else _gfx.fillRect(x, y, w, h, color);
  }
  void drawLine(int x0, int y0, int x1, int y1, uint16_t color) override {
    _gfx.drawLine(x0, y0, x1, y1, color);
  }

  Gfx &target() { return _gfx; }

private:
  Gfx &_gfx;
  FaceRect _area;
};

#endif
