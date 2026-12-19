#ifndef ANGER_AFTER_EYE_TOUCH_H
#define ANGER_AFTER_EYE_TOUCH_H

// Poke the eyes too often and the robot gets mad: after 3 presses on an eye (setTouches()) it turns
// Angry and shakes, stays angry for a while, then goes back to the expression it had.
// An example interaction:
// #include <interactions/ex/AngerAfterEyeTouch.h> in the sketch.
//
//   FaceTouch touch;
//   AngerAfterEyeTouch anger;                    // mad on the 3rd eye touch
//   interactions.add(anger).attach(&touch);
//   anger.setTouches(5);                         // or on the 5th
//
// Touches only count while it is calm, and the count starts over after setForgetTime() with
// no eye touch, so it takes a run of pokes, not 3 touches spread over a day.

#include "../InteractionBase.h"

class AngerAfterEyeTouch : public InteractionBase {
public:
  AngerAfterEyeTouch &attach(const FaceTouch *touch) {
    _touch = touch;
    _seen = touch ? touch->presses : 0;  // presses before this are not ours
    return *this;
  }

  // Eye touches it takes to get angry (at least 1; default 3).
  AngerAfterEyeTouch &setTouches(uint8_t n) {
    _touches = n ? n : 1;
    return *this;
  }
  // The count starts over after this long with no eye touch, in ms (default 10 s; 0 = never).
  AngerAfterEyeTouch &setForgetTime(uint32_t ms) {
    _forgetMs = ms;
    return *this;
  }
  // How long it stays angry, in ms (default 3 s).
  AngerAfterEyeTouch &setAngryTime(uint32_t ms) {
    _angryMs = ms;
    return *this;
  }
  // The shake: how long and how far, see Animated_Face::shake() (default 700 ms, 6 px).
  AngerAfterEyeTouch &setShake(uint16_t ms, uint8_t px) {
    _shakeMs = ms;
    _shakePx = px;
    return *this;
  }
  // How far outside an eye a touch still counts, in pixels (default 20).
  AngerAfterEyeTouch &setMargin(int px) {
    _margin = px < 0 ? 0 : px;
    return *this;
  }

  uint8_t touches() const { return _touches; }  // eye touches it takes (setTouches())
  uint8_t count() const { return _count; }  // eye touches so far
  bool angry() const { return _angry; }

protected:
  bool check() override {
    countTouches();
    return _angry || _count >= _touches;  // getting angry, or already (to calm down later)
  }

  void perform() override {
    if (!_angry) {  // the last straw
      _angry = true;
      _count = 0;
      _before = face().expression();
      _until = now() + _angryMs;
      face().setEyeExpression(Angry);
      face().shake(_shakeMs, _shakePx);
    } else if ((long)(now() - _until) >= 0) {  // calmed down
      _angry = false;
      if (face().expression() == Angry)  // unless something else changed it meanwhile
        face().setEyeExpression(_before);
    }
  }

private:
  void countTouches() {
    if (!_touch) return;
    const FaceTouch &t = *_touch;
    if (t.presses == _seen) return;
    _seen = t.presses;
    if (_angry || face().eyeAt(t.x, t.y, _margin) < 0) return;
    if (_count && _forgetMs && now() - _last > _forgetMs) _count = 0;  // too long ago: start over
    _last = now();
    if (_count < 255) _count++;
  }

  const FaceTouch *_touch = nullptr;
  uint16_t _seen = 0;
  uint8_t _touches = 3;
  uint8_t _count = 0;
  unsigned long _last = 0;
  uint32_t _forgetMs = 10000;
  uint32_t _angryMs = 3000;
  uint16_t _shakeMs = 700;
  uint8_t _shakePx = 6;
  int _margin = 20;
  bool _angry = false;
  unsigned long _until = 0;
  eEmotions _before = Normal;
};

#endif
