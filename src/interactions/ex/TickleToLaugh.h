#ifndef TICKLE_TO_LAUGH_H
#define TICKLE_TO_LAUGH_H

// Tickle the robot: setTaps() quick taps (default 4) within setWindow() (default 1.5 s),
// anywhere on the screen, and it turns Excited and giggles (a small shake) for
// setLaughTime() (default 2 s), then goes back to the expression it had. An example
// interaction: #include <interactions/ex/TickleToLaugh.h> in the sketch.
//
//   FaceTouch touch;
//   TickleToLaugh tickle;
//   interactions.add(tickle).attach(&touch);

#include "../InteractionBase.h"

class TickleToLaugh : public InteractionBase {
public:
  TickleToLaugh &attach(const FaceTouch *touch) {
    _touch = touch;
    _seen = touch ? touch->presses : 0;  // presses before this are not ours
    return *this;
  }

  // Taps it takes (at least 1; default 4).
  TickleToLaugh &setTaps(uint8_t n) {
    _taps = n ? n : 1;
    return *this;
  }
  // The taps must all land within this long, in ms (default 1.5 s).
  TickleToLaugh &setWindow(uint32_t ms) {
    _windowMs = ms;
    return *this;
  }
  // How long it laughs, in ms (default 2 s).
  TickleToLaugh &setLaughTime(uint32_t ms) {
    _laughMs = ms;
    return *this;
  }
  // The giggle: how long and how far the face shakes (default 400 ms, 3 px; 0 ms = none).
  TickleToLaugh &setGiggle(uint16_t ms, uint8_t px) {
    _giggleMs = ms;
    _gigglePx = px;
    return *this;
  }

  uint8_t count() const { return _count; }  // taps in the current run
  bool laughing() const { return _laughing; }

protected:
  bool check() override {
    if (_touch && _touch->presses != _seen) {
      const uint16_t n = _touch->presses - _seen;  // usually 1
      _seen = _touch->presses;
      if (!_laughing) {
        if (_count == 0 || now() - _first > _windowMs) {  // a new run of taps
          _first = now();
          _count = 0;
        }
        _count = _count + n > 255 ? 255 : _count + n;
      }
    }
    if (_laughing) return (long)(now() - _until) >= 0;
    return _count >= _taps;
  }

  void perform() override {
    if (!_laughing) {  // tickled
      _laughing = true;
      _count = 0;
      _before = face().expression();
      _until = now() + _laughMs;
      face().setEyeExpression(Excited);
      if (_giggleMs) face().shake(_giggleMs, _gigglePx);
    } else {  // done laughing
      _laughing = false;
      if (face().expression() == Excited)  // unless something else changed it meanwhile
        face().setEyeExpression(_before);
    }
  }

private:
  const FaceTouch *_touch = nullptr;
  uint16_t _seen = 0;
  uint8_t _taps = 4;
  uint8_t _count = 0;
  unsigned long _first = 0;
  uint32_t _windowMs = 1500;
  uint32_t _laughMs = 2000;
  uint16_t _giggleMs = 400;
  uint8_t _gigglePx = 3;
  bool _laughing = false;
  unsigned long _until = 0;
  eEmotions _before = Normal;
};

#endif
