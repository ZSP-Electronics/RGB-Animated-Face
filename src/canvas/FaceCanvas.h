#ifndef FACE_CANVAS_H
#define FACE_CANVAS_H

// What the face draws through. Animated_Face knows no graphics library: render() paints with
// these four calls, and an adapter forwards them to the real target.
//
//   GfxCanvas.h   any library with Adafruit_GFX-style calls: TFT_eSPI, TFT_eSprite,
//                 Adafruit_GFX, Arduino_GFX, LovyanGFX
//   ZgfxCanvas.h  a zgfx::Canvas (ZGFX), honouring its clip rect
//
// The adapters are header-only and included by the sketch, never by the library, so a
// project only needs the graphics library it actually uses.
//
// To support another target, derive from FaceCanvas and implement clear, fillRoundRect and
// drawLine; fillPolygon has a built-in scanline fill (drawn with drawLine) that an adapter
// may replace with its library's own. fillRoundRectGradient (gradient eyes) falls back to
// one solid colour, the blend halfway between the gradient's two; ZgfxCanvas draws it. Colours are RGB565. The face only asks for shapes it
// has already cleaned up: w and h are at least 1, 0 <= radius <= min(w, h) / 2, and a
// polygon has 3 to MAX_POLY points, so an adapter can pass them straight through.

#include <stdint.h>

// A rectangle in face coordinates (the dirty areas takeDirty() reports).
struct FaceRect {
  int16_t x;
  int16_t y;
  int16_t w;
  int16_t h;
  bool empty() const { return w <= 0 || h <= 0; }
  bool operator==(const FaceRect &o) const { return x == o.x && y == o.y && w == o.w && h == o.h; }
  bool operator!=(const FaceRect &o) const { return !(*this == o); }
};

struct FacePoint {
  int16_t x;
  int16_t y;
};

// A colour that varies across a shape: two RGB565 colours and the direction between them.
// The face uses it for gradient eyes (Animated_Face::setEyeColor(const FaceGradient &)).
//   Vertical    c0 at the top, c1 at the bottom
//   Horizontal  c0 at the left, c1 at the right
//   Radial      c0 at the centre, c1 at the edge
// Solid draws c0 alone. Only adapters for libraries that fill gradients draw it as one
// (ZgfxCanvas); the rest fill the halfway blend.
struct FaceGradient {
  enum Kind : uint8_t { Solid, Vertical, Horizontal, Radial };
  Kind kind;
  uint16_t c0;
  uint16_t c1;

  static FaceGradient solid(uint16_t c) { return FaceGradient{Solid, c, c}; }
  static FaceGradient vertical(uint16_t top, uint16_t bottom) { return FaceGradient{Vertical, top, bottom}; }
  static FaceGradient horizontal(uint16_t left, uint16_t right) { return FaceGradient{Horizontal, left, right}; }
  static FaceGradient radial(uint16_t centre, uint16_t edge) { return FaceGradient{Radial, centre, edge}; }

  // Draws as one colour: Solid, or both colours the same.
  bool isSolid() const { return kind == Solid || c0 == c1; }
  // The colour halfway from c0 to c1, per RGB565 channel (what a non-gradient target fills).
  uint16_t midpoint() const;
};

class FaceCanvas {
public:
  static constexpr int MAX_POLY = 48;  // most points the face puts in one polygon

  virtual ~FaceCanvas() {}
  // Fill the area being redrawn (the whole target, or the part the adapter limits it to).
  virtual void clear(uint16_t color) = 0;
  virtual void fillRoundRect(int x, int y, int w, int h, int radius, uint16_t color) = 0;
  virtual void drawLine(int x0, int y0, int x1, int y1, uint16_t color) = 0;
  // pts[0] -> ... -> pts[n-1] -> pts[0], filled (even-odd), outline included. The eyelids.
  virtual void fillPolygon(const FacePoint *pts, int n, uint16_t color);
  // fillRoundRect shaded by g, which runs across `box` (the eye's full open box, so the
  // colours stay put while the shape inside it blinks or bulges). g is never Solid here.
  // Default: fillRoundRect in g.midpoint().
  virtual void fillRoundRectGradient(int x, int y, int w, int h, int radius, const FaceGradient &g,
                                     const FaceRect &box);
};

#endif
