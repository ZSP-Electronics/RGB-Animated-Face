// The face drawn with ZGFX: a zgfx::Screen owns the face (as a widget, FaceWidget.h in this
// folder) plus a label and two buttons, and repaints only what changed.
//
// ZGFX draws into a frame buffer in memory; it has no display driver. This sketch keeps the
// frame buffer in PSRAM and copies just the repainted areas to the panel with TFT_eSPI, so
// a blink sends a few thousand pixels instead of the whole screen.
//
//   < / >        the buttons step through the expressions (touch panel)
//   p / n        the same from the Serial Monitor (115200 baud), without a touch panel
//
// Needs:
//   ZGFX 2.1 or later   https://github.com/ZSP-Electronics/ZGFX (Sketch > Include Library >
//                       Add .ZIP Library... with the repository's zip)
//   TFT_eSPI            configured for your board (User_Setup.h); touch needs TOUCH_CS and a
//                       calibration (tft.setTouch())
//   SCREEN_W x SCREEN_H below: your panel's size after setRotation(1), and that many pixels
//                       * 2 bytes of RAM for the frame buffer (PSRAM on an ESP32-S3)

#include <TFT_eSPI.h>
#include <zGFX.h>
#include <RGBRoboFace.h>
#include "FaceWidget.h"

#define SCREEN_W 320
#define SCREEN_H 240
#define BAR_H 40  // the label and buttons along the bottom

TFT_eSPI tft;

// The frame buffer ZGFX draws into, and a small strip in internal RAM that Screen::render()
// draws each area in first (faster than drawing straight into PSRAM).
zgfx::color_t *frame = nullptr;
zgfx::color_t scratch[SCREEN_W * 16];

zgfx::Screen screen(SCREEN_W, SCREEN_H, zgfx::colors::Black);
FaceWidget faceWidget(zgfx::Rect{0, 0, SCREEN_W, SCREEN_H - BAR_H});
zgfx::Button prevButton(zgfx::Rect{4, SCREEN_H - BAR_H + 4, 56, BAR_H - 8}, "<");
zgfx::Button nextButton(zgfx::Rect{SCREEN_W - 60, SCREEN_H - BAR_H + 4, 56, BAR_H - 8}, ">");
zgfx::Label nameLabel(zgfx::Rect{64, SCREEN_H - BAR_H + 12, SCREEN_W - 128, 16}, "Normal",
                      zgfx::colors::White, zgfx::colors::Black, 2);

const char *const NAMES[EMOTIONS_COUNT] = {
    "Normal", "Happy",   "Excited", "Surprised", "Focused", "Annoyed",  "Skeptic", "Angry",
    "Furious", "Disgust", "Sad",     "Worried",   "Confused", "Tired",  "Sleep"};

int expression = Normal;

void showExpression(int e) {
  expression = (e + EMOTIONS_COUNT) % EMOTIONS_COUNT;
  faceWidget.face().setEyeExpression((eEmotions)expression);
  nameLabel.setText(NAMES[expression]);  // the label repaints itself, nothing else
}

void onPrev(void *) { showExpression(expression - 1); }
void onNext(void *) { showExpression(expression + 1); }

void setup() {
  Serial.begin(115200);

  tft.init();
  tft.setRotation(1);
  tft.setSwapBytes(true);  // ZGFX keeps plain RGB565; the panel wants the bytes swapped
  tft.fillScreen(TFT_BLACK);
  if (tft.width() != SCREEN_W || tft.height() != SCREEN_H)
    Serial.println("SCREEN_W / SCREEN_H do not match the panel: change them at the top");

#if defined(ESP32)
  frame = (zgfx::color_t *)ps_malloc(SCREEN_W * SCREEN_H * sizeof(zgfx::color_t));
#endif
  if (!frame) frame = (zgfx::color_t *)malloc(SCREEN_W * SCREEN_H * sizeof(zgfx::color_t));
  if (!frame) {
    Serial.println("Not enough memory for the frame buffer");
    while (true) delay(1000);
  }

  RGBroboFace &face = faceWidget.face();
  face.setEyeWidth(80);
  face.setEyeHeight(90);
  face.setEyeBorderradius(24);
  face.setEyeSpacebetween(24);
  face.addMouth(true);
  face.setAutoblinker(true, 2, 4);
  face.setCuriosity(true);
  // Gradient eyes: ZGFX (2.1+) draws them as real gradients.
  face.setEyeColor(FaceGradient::vertical(CYAN, BLUE));
  face.setEyeExpression(Normal);

  prevButton.setOnClick(onPrev, nullptr);
  nextButton.setOnClick(onNext, nullptr);

  screen.add(&faceWidget);
  screen.add(&nameLabel);
  screen.add(&prevButton);
  screen.add(&nextButton);
  screen.invalidateAll();  // the first frame draws everything

  Serial.println("ZGFX face: p / n for the previous / next expression");
}

// Touch panel -> zgfx::TouchEvent (Down, Move while held, Up), for the buttons.
void readTouch() {
#ifdef TOUCH_CS
  static bool down = false;
  static int16_t lastX = 0, lastY = 0;
  uint16_t x, y;
  if (tft.getTouch(&x, &y)) {
    lastX = x;
    lastY = y;
    screen.touch(zgfx::TouchEvent{down ? zgfx::TouchEvent::Move : zgfx::TouchEvent::Down, lastX, lastY, 0});
    down = true;
  } else if (down) {
    screen.touch(zgfx::TouchEvent{zgfx::TouchEvent::Up, lastX, lastY, 0});
    down = false;
  }
#endif
}

void readSerial() {
  while (Serial.available()) {
    const char c = Serial.read();
    if (c == 'p') onPrev(nullptr);
    if (c == 'n') onNext(nullptr);
  }
}

// Copies one area of the frame buffer to the panel, a row at a time.
void pushArea(const zgfx::Rect &a) {
  tft.setAddrWindow(a.x, a.y, a.w, a.h);
  for (int row = 0; row < a.h; row++)
    tft.pushPixels(frame + (a.y + row) * SCREEN_W + a.x, a.w);
}

void loop() {
  readTouch();
  readSerial();
  faceWidget.tick();  // advances the face, invalidates what moved

  // The areas the Screen is about to repaint (it also repeats last frame's, which a
  // double-buffered display needs; here it only costs a little).
  zgfx::Rect areas[zgfx::DirtyTracker::MAX_RECTS];
  const uint8_t n = screen.dirty().redrawRects(areas, zgfx::DirtyTracker::MAX_RECTS);

  zgfx::Canvas canvas(frame, SCREEN_W, SCREEN_H);
  if (screen.render(canvas, scratch, sizeof(scratch) / sizeof(scratch[0]))) {
    tft.startWrite();
    for (uint8_t i = 0; i < n; i++) {
      const zgfx::Rect a = areas[i].intersect(canvas.bounds());
      if (!a.empty()) pushArea(a);
    }
    tft.endWrite();
  }
  screen.endFrame();
}
