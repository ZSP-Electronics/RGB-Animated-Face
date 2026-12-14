#ifndef RGB_ROBOFACE_H
#define RGB_ROBOFACE_H

#include <Arduino.h>
#include "Animated_Face.h"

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
  // Worried,
  Tired,
  Sleep,
  // Scared,
  EMOTIONS_COUNT
};

class RGBroboFace : public Animated_Face {
public:
  RGBroboFace(int width, int height);
  RGBroboFace();

  using Animated_Face::begin; // begin(width, height): the zgfx path (RoboFaceWidget)

#if ROBOFACE_TFT_ESPI
  // Draw into a 16-bit TFT_eSprite. update() advances the face and, when it changed,
  // renders a whole frame into the sprite's memory, in the byte order the sprite uses
  // itself (found by drawing one pixel through it), so the result matches what v0.x drew.
  void begin(TFT_eSprite *sprite, bool dbug = false);
  void update();
#endif

  //void ClearVariations();

  void setEyeExpression(eEmotions emotion);




private:
  EmotionLvls _emotions;
  int _lastEmotion = -1;  // for the trace: only a change of expression is reported

#if ROBOFACE_TFT_ESPI
  TFT_eSprite *_sprite = nullptr;
  bool _spriteSwap = false;  // sprite stores RGB565 byte-swapped
  bool _spriteDrawn = false; // a first frame has been rendered
#endif

  void GoTo_Normal();
};

#endif