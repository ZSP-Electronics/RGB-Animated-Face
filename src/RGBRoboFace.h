#ifndef RGB_ROBOFACE_H
#define RGB_ROBOFACE_H

#include <Arduino.h>
#include "Animated_Face.h"
#include "canvas/GfxCanvas.h"

// Optional TFT_eSPI sprite target, for sketches written against v0.x: begin(&sprite) and
// update() each loop, then push the sprite as before. Compiled only where TFT_eSPI is.
#if __has_include(<TFT_eSPI.h>)
  #include <TFT_eSPI.h>
  #define ROBOFACE_TFT_ESPI 1
#else
  #define ROBOFACE_TFT_ESPI 0
#endif


struct EmotionLvls {
  uint8_t happiness;
  uint8_t surprise;
  uint8_t sadness;
  uint8_t tired;
  uint8_t anger;
  uint8_t fear;
  uint8_t disgust;
  uint8_t love;
};

enum eEmotions {
  Normal = 0,
  Happy,
  Excited,
  Surprised,
  Focused,
  Annoyed,
  Skeptic,
  // Frustrated,
  // Unimpressed,
  // Squint,
  // Suspicious,
  Angry,
  Furious,
  Disgust,
  Sad,
  Worried,
  Confused,
  Tired,
  Sleep,
  // Scared,
  EMOTIONS_COUNT
};

class RGBroboFace : public Animated_Face {
public:
  RGBroboFace(int width, int height);
  RGBroboFace();

  using Animated_Face::begin; // begin(width, height): any FaceCanvas (tick / takeDirty / render)

#if ROBOFACE_TFT_ESPI
  // Draw into a TFT_eSprite. update() advances the face and, when it changed, redraws the
  // whole sprite through the sprite's own drawing calls (GfxCanvas), so the colours land in
  // whatever byte order the sprite keeps.
  //
  // Defined here, inline, on purpose: they are compiled with the sketch, which always sees
  // TFT_eSPI. The library's own .cpp may be built without TFT_eSPI on its include path
  // (PlatformIO, Arduino IDE), and then these would never be compiled and fail to link.
  void begin(TFT_eSprite *sprite, bool dbug = false) {
    _sprite = sprite;
    _spriteDrawn = false;
    Animated_Face::begin(sprite ? sprite->width() : 0, sprite ? sprite->height() : 0, dbug);
  }

  void update() {
    TFT_eSprite *spr = (TFT_eSprite *)_sprite;
    if (!spr || !spr->created()) return; // no sprite, or createSprite() failed
    tick();
    FaceRect dirty[MAX_DIRTY];
    if (!takeDirty(dirty) && _spriteDrawn) return; // nothing moved: the sprite is still right
    GfxCanvas<TFT_eSprite> canvas(*spr);
    render(canvas); // clears to the background first, so the old frame does not matter
    _spriteDrawn = true;
  }
#endif

  //void ClearVariations();

  void setEyeExpression(eEmotions emotion);
  // The last expression set (Normal before any).
  eEmotions expression() const { return _lastEmotion < 0 ? Normal : (eEmotions)_lastEmotion; }




private:
  EmotionLvls _emotions;
  int _lastEmotion = -1;  // for the trace: only a change of expression is reported

  // Sprite adapter state. Declared whether or not TFT_eSPI is found, so the class has the
  // same layout in the library's .cpp and in the sketch (which may disagree about that).
  void *_sprite = nullptr;   // TFT_eSprite*
  bool _spriteDrawn = false; // a first frame has been rendered

  void GoTo_Normal();
};

#endif