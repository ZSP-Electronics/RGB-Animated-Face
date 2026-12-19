#ifndef FACE_WIDGET_H
#define FACE_WIDGET_H

// The face as a zgfx::Widget, so a zgfx::Screen can own it next to other widgets.
//
// tick() (once per loop) advances the face and invalidates only the areas that moved, so
// the Screen repaints just those. draw() renders the face through ZgfxCanvas, at the
// widget's position. Needs ZGFX 2.1 or later.

#include <zGFX.h>
#include <RGBRoboFace.h>
#include <canvas/ZgfxCanvas.h>

class FaceWidget : public zgfx::Widget {
public:
  explicit FaceWidget(const zgfx::Rect &area) : zgfx::Widget(area), _face(area.w, area.h) {
    _face.begin(area.w, area.h);
  }

  RGBroboFace &face() { return _face; }

  void tick() {
    _face.tick();
    FaceRect dirty[Animated_Face::MAX_DIRTY];
    const uint8_t n = _face.takeDirty(dirty);
    for (uint8_t i = 0; i < n; i++) {
      zgfx::Rect r = toZgfx(dirty[i]);  // the face works from its own (0, 0)
      r.x += _bounds.x;
      r.y += _bounds.y;
      invalidate(r);
    }
  }

  void draw(zgfx::Canvas &c) override {
    ZgfxCanvas canvas(c);
    _face.render(canvas, _bounds.x, _bounds.y);
  }
  // render() paints every pixel of its area, so the Screen skips clearing under it.
  bool opaque() const override { return true; }

private:
  RGBroboFace _face;
};

#endif
