#ifndef BOREDOM_H
#define BOREDOM_H

// Leave the robot alone and it gets bored: when its expression has not changed for
// setBoredTime() (default 3 min) it turns Skeptic, and after setTiredTime() more (default
// 2 min) Tired. Any change of expression from elsewhere starts the clock over. With a touch
// attached (optional), a touch also cheers it up, back to the expression it had. An example
// interaction: #include <interactions/ex/Boredom.h> in the sketch.
//
//   Boredom boredom;
//   interactions.add(boredom);              // or .attach(&touch)
//
// It does not get bored while asleep.

#include "../InteractionBase.h"

class Boredom : public InteractionBase {
public:
  Boredom &attach(const FaceTouch *touch) {
    _touch = touch;
    _seen = touch ? touch->presses : 0;
    return *this;
  }

  // How long without a change before it is bored, in ms (default 3 min).
  Boredom &setBoredTime(uint32_t ms) {
    _boredMs = ms;
    return *this;
  }
  // How long bored before it is tired, in ms (default 2 min; 0 = never).
  Boredom &setTiredTime(uint32_t ms) {
    _tiredMs = ms;
    return *this;
  }

  uint8_t stage() const { return _stage; }  // 0 fine, 1 bored (Skeptic), 2 tired

protected:
  bool check() override {
    const eEmotions e = face().expression();
    if ((int)e != _last || e == Sleep) {  // changed elsewhere (or asleep): start over
      _last = e;
      _stage = 0;
      _since = now();
    }
    if (_touch && _touch->presses != _seen) {
      _seen = _touch->presses;
      if (_stage > 0) {
        _cheer = true;
        return true;
      }
      _since = now();  // someone is here
    }
    if (_stage == 0) return now() - _since >= _boredMs;
    if (_stage == 1) return _tiredMs && now() - _since >= _tiredMs;
    return false;
  }

  void perform() override {
    if (_cheer) {  // someone came back
      _cheer = false;
      _stage = 0;
      show(_before);
    } else if (_stage == 0) {
      _before = face().expression();
      _stage = 1;
      show(Skeptic);
    } else {
      _stage = 2;
      show(Tired);
    }
    _since = now();
  }

private:
  void show(eEmotions e) {
    face().setEyeExpression(e);
    _last = e;  // our own change: not a reason to start over
  }

  const FaceTouch *_touch = nullptr;
  uint16_t _seen = 0;
  uint32_t _boredMs = 180000;
  uint32_t _tiredMs = 120000;
  int _last = -1;
  uint8_t _stage = 0;
  bool _cheer = false;
  unsigned long _since = 0;
  eEmotions _before = Normal;
};

#endif
