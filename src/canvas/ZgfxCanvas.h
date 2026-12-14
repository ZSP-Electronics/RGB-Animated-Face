#ifndef ZGFX_FACE_CANVAS_H
#define ZGFX_FACE_CANVAS_H

// FaceCanvas for ZGFX (https://github.com/ZSP-Electronics/ZGFX).
//
//   zgfx::Canvas c(pixels, w, h);
//   ZgfxCanvas canvas(c);
//   face.render(canvas);
//
// clear() fills the zgfx::Canvas' clip rect and every shape is clipped to it, so a
// zgfx::Screen can repaint just the dirty areas. toZgfx() converts the rects takeDirty()
// reports, for invalidate().
//
// Header-only: include it from the sketch. Needs ZGFX in the project; the face itself does not.

#include <zGFX.h>
#include "FaceCanvas.h"

inline zgfx::Rect toZgfx(const FaceRect &r) { return zgfx::Rect{r.x, r.y, r.w, r.h}; }

class ZgfxCanvas : public FaceCanvas {
public:
  explicit ZgfxCanvas(zgfx::Canvas &c) : _c(c) {}

  void clear(uint16_t color) override { _c.clear(color); }
  void fillRoundRect(int x, int y, int w, int h, int r, uint16_t color) override {
    _c.fillRoundRect(zgfx::Rect{(int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h}, r, color);
  }
  void drawLine(int x0, int y0, int x1, int y1, uint16_t color) override { _c.drawLine(x0, y0, x1, y1, color); }
  // ZGFX's own polygon fill (ZGFX 2.0+), clipped like everything else.
  void fillPolygon(const FacePoint *pts, int n, uint16_t color) override {
    if (n < 1 || n > MAX_POLY) return;
    zgfx::Point zp[MAX_POLY];
    for (int i = 0; i < n; i++) zp[i] = zgfx::Point{pts[i].x, pts[i].y};
    _c.fillPolygon(zp, n, color, zgfx::FillRule::EvenOdd);
  }

  zgfx::Canvas &target() { return _c; }

private:
  zgfx::Canvas &_c;
};

#endif
