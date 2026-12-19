#ifndef HAPPY_ON_GENTLE_TAP_H
#define HAPPY_ON_GENTLE_TAP_H

// A friendly tap: touch the screen anywhere but the eyes and the robot turns Happy for
// setHappyTime() (default 2 s), then goes back to the expression it had. Another tap while it
// is happy keeps it happy for longer. An example interaction:
// #include <interactions/ex/HappyOnGentleTap.h> in the sketch.
//
//   FaceTouch touch;
//   HappyOnGentleTap gentleTap;
//   interactions.add(gentleTap).attach(&touch);
//
// Touches on an eye, or within setMargin() pixels of one (default 20), are left to the eye
// interactions (EyeTouchBlink, AngerAfterEyeTouch, ...).

#include "../InteractionBase.h"

class HappyOnGentleTap : public InteractionBase {
public:
  HappyOnGentleTap &attach(const FaceTouch *touch) {
    _touch = touch;
    _seen = touch ? touch->presses : 0;  // presses before this are not ours
    return *this;
  }

  // How long it stays happy after a tap, in ms (default 2 s).
  HappyOnGentleTap &setHappyTime(uint32_t ms) {
    _happyMs = ms;
    return *this;
  }
  // How far outside an eye a touch still counts as on the eye, in pixels (default 20).
  HappyOnGentleTap &setMargin(int px) {
    _margin = px < 0 ? 0 : px;
    return *this;
  }

  bool happy() const { return _happy; }

protected:
  bool check() override {
    if (_touch && _touch->presses != _seen) {
      _seen = _touch->presses;
      _tapped = face().eyeAt(_touch->x, _touch->y, _margin) < 0;  // not on an eye
    }
    return _tapped || (_happy && (long)(now() - _until) >= 0);
  }

  void perform() override {
    if (_tapped) {  // a tap: happy (or happy for longer)
      _tapped = false;
      if (!_happy) _before = face().expression();
      _happy = true;
      _until = now() + _happyMs;
      face().setEyeExpression(Happy);
    } else {  // time is up
      _happy = false;
      if (face().expression() == Happy)  // unless something else changed it meanwhile
        face().setEyeExpression(_before);
    }
  }

private:
  const FaceTouch *_touch = nullptr;
  uint16_t _seen = 0;
  bool _tapped = false;
  bool _happy = false;
  unsigned long _until = 0;
  uint32_t _happyMs = 2000;
  int _margin = 20;
  eEmotions _before = Normal;
};

#endif
