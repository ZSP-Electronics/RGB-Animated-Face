#include "FaceCanvas.h"
#include <math.h>

// The fallback polygon fill, for targets without one of their own (Adafruit_GFX, TFT_eSPI).
// Even-odd scanline fill: vertices are pixel centres; on each row the pixels between a pair
// of edge crossings are filled, then the outline on top covers the edge pixels (as ZGFX does).
// The face's polygons are small (MAX_POLY points), so crossings live on the stack.
void FaceCanvas::fillPolygon(const FacePoint *pts, int n, uint16_t color) {
  if (!pts || n < 1 || n > MAX_POLY) return;
  if (n >= 3) {
    int top = pts[0].y, bottom = pts[0].y;
    for (int i = 1; i < n; i++) {
      if (pts[i].y < top) top = pts[i].y;
      if (pts[i].y > bottom) bottom = pts[i].y;
    }
    float xs[MAX_POLY];
    for (int y = top; y <= bottom; y++) {
      const float cy = (float)y;  // vertices are pixel centres, so is row y
      int k = 0;
      for (int i = 0; i < n; i++) {
        const FacePoint &a = pts[i];
        const FacePoint &b = pts[i + 1 < n ? i + 1 : 0];
        if (a.y == b.y) continue;
        const bool down = a.y < b.y;
        const float y0 = down ? a.y : b.y, y1 = down ? b.y : a.y;
        if (cy < y0 || cy >= y1) continue;  // half-open: a shared vertex counts once
        const float x = a.x + (cy - a.y) * (float)(b.x - a.x) / (float)(b.y - a.y);
        int j = k++;  // insertion sort, k is small
        while (j > 0 && xs[j - 1] > x) {
          xs[j] = xs[j - 1];
          j--;
        }
        xs[j] = x;
      }
      for (int i = 0; i + 1 < k; i += 2) {
        // the pixels between the two crossings
        const int xl = (int)ceilf(xs[i]);
        const int xr = (int)floorf(xs[i + 1]);
        if (xr >= xl) drawLine(xl, y, xr, y, color);
      }
    }
  }
  if (n == 1) {
    drawLine(pts[0].x, pts[0].y, pts[0].x, pts[0].y, color);
    return;
  }
  for (int i = 0; i < n; i++) {
    const FacePoint &a = pts[i];
    const FacePoint &b = pts[i + 1 < n ? i + 1 : 0];
    drawLine(a.x, a.y, b.x, b.y, color);
  }
}

uint16_t FaceGradient::midpoint() const {
  if (kind == Solid) return c0;
  const int r = (((c0 >> 11) & 0x1F) + ((c1 >> 11) & 0x1F) + 1) / 2;
  const int g = (((c0 >> 5) & 0x3F) + ((c1 >> 5) & 0x3F) + 1) / 2;
  const int b = ((c0 & 0x1F) + (c1 & 0x1F) + 1) / 2;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

// Targets without gradient fills: one solid colour, the blend halfway between the two.
void FaceCanvas::fillRoundRectGradient(int x, int y, int w, int h, int radius, const FaceGradient &g,
                                       const FaceRect &) {
  fillRoundRect(x, y, w, h, radius, g.midpoint());
}
