#ifndef EMOTION_COLOR_H
#define EMOTION_COLOR_H

// The eyes take a colour from the current emotion, fading from one to the next whenever the
// expression changes (over Animated_Face::setColorFadeTime()). An example interaction:
// #include <interactions/ex/EmotionColor.h> in the sketch.
//
//   EmotionColor emotionColor;
//   interactions.add(emotionColor);             // no inputs: it watches face().expression()
//
// Default colours: Angry red, Excited orange, Happy yellow, Disgust green, Sad blue,
// Worried grey. Every other emotion fades back to the base colour: the eye colour the face
// had before, unless setBaseColor() fixes one. setColor() / clearColor() change the table.

#include "../InteractionBase.h"

class EmotionColor : public InteractionBase {
public:
  static constexpr uint16_t WORRIED_GREY = 0x8410;  // mid grey (RGB565)

  EmotionColor() {
    for (int i = 0; i < EMOTIONS_COUNT; i++) _has[i] = false;
    setColor(Angry, RED);
    setColor(Excited, ORANGE);
    setColor(Happy, YELLOW);
    setColor(Disgust, GREEN);
    setColor(Sad, BLUE);
    setColor(Worried, WORRIED_GREY);
  }

  // The eye colour for an emotion (replaces its default).
  EmotionColor &setColor(eEmotions e, uint16_t color) {
    if (valid(e)) {
      _colors[e] = color;
      _has[e] = true;
    }
    return *this;
  }
  // That emotion uses the base colour instead.
  EmotionColor &clearColor(eEmotions e) {
    if (valid(e)) _has[e] = false;
    return *this;
  }
  // Fixes the colour for emotions without one. By default the interaction keeps the face's
  // own eye colour (gradient included) from before it changed it, so a colour the sketch
  // sets in the meantime is kept too.
  EmotionColor &setBaseColor(const FaceGradient &g) {
    _base[LEFT] = _base[RIGHT] = g;
    _fixedBase = true;
    return *this;
  }
  EmotionColor &setBaseColor(uint16_t color) { return setBaseColor(FaceGradient::solid(color)); }

  bool hasColor(eEmotions e) const { return valid(e) && _has[e]; }
  uint16_t color(eEmotions e) const { return hasColor(e) ? _colors[e] : 0; }

protected:
  bool check() override { return face().expression() != _last; }

  void perform() override {
    const eEmotions e = face().expression();
    const bool wasOurs = _last >= 0 && hasColor((eEmotions)_last);
    // Leaving an emotion without a colour: what the eyes show now is the base to come back to
    // (unless a fade is still under way, when it is only part of the way there).
    if (!_fixedBase && !wasOurs && !face().colorFading()) {
      _base[LEFT] = face().eyeColor(LEFT);
      _base[RIGHT] = face().eyeColor(RIGHT);
    }
    _last = e;
    if (hasColor(e))
      face().setEyeColor(_colors[e]);
    else if (wasOurs || _fixedBase)
      face().setEyeColor(_base[LEFT], _base[RIGHT]);
  }

private:
  static bool valid(eEmotions e) { return (int)e >= 0 && (int)e < EMOTIONS_COUNT; }

  uint16_t _colors[EMOTIONS_COUNT];
  bool _has[EMOTIONS_COUNT];
  FaceGradient _base[2] = {FaceGradient::solid(WHITE), FaceGradient::solid(WHITE)};
  bool _fixedBase = false;
  int _last = -1;  // the expression last coloured for (-1: none yet)
};

#endif
