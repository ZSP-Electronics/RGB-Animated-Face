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
// may replace with its library's own. Colours are RGB565. The face only asks for shapes it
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
};

#endif
