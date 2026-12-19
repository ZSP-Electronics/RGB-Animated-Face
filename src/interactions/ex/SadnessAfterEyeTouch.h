#ifndef SADNESS_AFTER_EYE_TOUCH_H
#define SADNESS_AFTER_EYE_TOUCH_H

// Poke the eyes too often and the robot cries: after 3 presses on an eye (setTouches()) it turns
// Sad with tears falling, cries for a while, then dries up and goes back to the expression
// it had. An example interaction:
// #include <interactions/ex/SadnessAfterEyeTouch.h> in the sketch.
//
//   FaceTouch touch;
//   SadnessAfterEyeTouch sadness;                // cries on the 3rd eye touch
//   interactions.add(sadness).attach(&touch);
//   sadness.setTouches(10);                      // or on the 10th
//
// Touches only count while it is not crying, and the count starts over after
// setForgetTime() with no eye touch.

#include "../InteractionBase.h"

class SadnessAfterEyeTouch : public InteractionBase {
public:
  SadnessAfterEyeTouch &attach(const FaceTouch *touch) {
    _touch = touch;
    _seen = touch ? touch->presses : 0;  // presses before this are not ours
    return *this;
  }

  // Eye touches it takes to cry (at least 1; default 3).
  SadnessAfterEyeTouch &setTouches(uint8_t n) {
    _touches = n ? n : 1;
    return *this;
  }
  // The count starts over after this long with no eye touch, in ms (default 10 s; 0 = never).
  SadnessAfterEyeTouch &setForgetTime(uint32_t ms) {
    _forgetMs = ms;
    return *this;
  }
  // How long it cries, in ms (default 4 s).
  SadnessAfterEyeTouch &setCryTime(uint32_t ms) {
    _cryMs = ms;
    return *this;
  }
  // How far outside an eye a touch still counts, in pixels (default 20).
  SadnessAfterEyeTouch &setMargin(int px) {
    _margin = px < 0 ? 0 : px;
    return *this;
  }

  uint8_t touches() const { return _touches; }  // eye touches it takes (setTouches())
  uint8_t count() const { return _count; }  // eye touches so far
  bool crying() const { return _crying; }

protected:
  bool check() override {
    countTouches();
    return _crying || _count >= _touches;  // starting to cry, or already (to stop later)
  }

  void perform() override {
    if (!_crying) {  // one poke too many
      _crying = true;
      _count = 0;
      _before = face().expression();
      _until = now() + _cryMs;
      face().setEyeExpression(Sad);
      face().setTears(true);
    } else if ((long)(now() - _until) >= 0) {  // cried it out
      _crying = false;
      face().setTears(false);
      if (face().expression() == Sad)  // unless something else changed it meanwhile
        face().setEyeExpression(_before);
    }
  }

private:
  void countTouches() {
    if (!_touch) return;
    const FaceTouch &t = *_touch;
    if (t.presses == _seen) return;
    _seen = t.presses;
    if (_crying || face().eyeAt(t.x, t.y, _margin) < 0) return;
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
  uint32_t _cryMs = 4000;
  int _margin = 20;
  bool _crying = false;
  unsigned long _until = 0;
  eEmotions _before = Normal;
};

#endif
