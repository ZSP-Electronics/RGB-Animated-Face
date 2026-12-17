#ifndef EYE_TOUCH_BLINK_H
#define EYE_TOUCH_BLINK_H

// Touch an eye and it blinks. An example interaction: Interactions.h includes it.
//
//   SharedTouch touch;
//   EyeTouchBlink eyeTouch;
//   interactions.add(eyeTouch).attach(&touch);
//
// A new press on an eye (or within margin() pixels of it) blinks that eye, or both with
// setBlinkBoth(true). Presses are counted, so a tap shorter than a frame is not missed.

#include "../InteractionBase.h"

class EyeTouchBlink : public InteractionBase {
public:
  EyeTouchBlink &attach(const SharedTouch *touch) {
    _touch = touch;
    _seen = touch ? touch->get().presses : 0;  // presses before this are not ours
    return *this;
  }

  // How far outside an eye a touch still counts, in pixels (default 20).
  EyeTouchBlink &setMargin(int px) {
    _margin = px < 0 ? 0 : px;
    return *this;
  }
  // Blink both eyes whichever one was touched (default: only the touched eye).
  EyeTouchBlink &setBlinkBoth(bool both) {
    _both = both;
    return *this;
  }

  // The eye the last blink was for: LEFT, RIGHT, or -1 before the first.
  int lastEye() const { return _eye; }

protected:
  bool check() override {
    if (!_touch) return false;
    const TouchState t = _touch->get();  // one locked copy: x, y and presses agree
    if (t.presses == _seen) return false;
    _seen = t.presses;
    _hit = face().eyeAt(t.x, t.y, _margin);
    return _hit >= 0;
  }

  void perform() override {
    _eye = _hit;
    face().blinkEyes(_both || _hit == LEFT, _both || _hit == RIGHT);
  }

private:
  const SharedTouch *_touch = nullptr;
  uint16_t _seen = 0;
  int _hit = -1;
  int _eye = -1;
  int _margin = 20;
  bool _both = false;
};

#endif
