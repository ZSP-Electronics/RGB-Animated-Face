#ifndef SQUINT_IN_BRIGHT_LIGHT_H
#define SQUINT_IN_BRIGHT_LIGHT_H

// The robot reacts to the light: above setBright() (default 800) it squints (Focused), below
// setDark() (default 100) it gets Tired, and in between it goes back to the expression it had.
// The light must stay at a new level for setSettleTime() (default 500 ms) first, so a passing
// shadow does nothing. An example interaction:
// #include <interactions/ex/SquintInBrightLight.h> in the sketch.
//
//   int light;                 // a light sensor reading, updated before face.tick()
//   SquintInBrightLight squint;
//   interactions.add(squint).attach(&light);

#include "../InteractionBase.h"

class SquintInBrightLight : public InteractionBase {
public:
  enum Light : uint8_t { Ok, Bright, Dark };

  SquintInBrightLight &attach(const int *light) {
    _light = light;
    return *this;
  }

  // Readings above this are bright (default 800).
  SquintInBrightLight &setBright(int level) {
    _bright = level;
    return *this;
  }
  // Readings below this are dark (default 100).
  SquintInBrightLight &setDark(int level) {
    _dark = level;
    return *this;
  }
  // How long the light must stay at a new level, in ms (default 500).
  SquintInBrightLight &setSettleTime(uint32_t ms) {
    _settleMs = ms;
    return *this;
  }

  Light light() const { return _state; }  // what it is reacting to now

protected:
  bool check() override {
    if (!_light) return false;
    const int l = *_light;
    const Light seen = l > _bright ? Bright : l < _dark ? Dark : Ok;
    if (seen != _pending) {  // the light changed: wait and see
      _pending = seen;
      _pendingSince = now();
    }
    return _pending != _state && now() - _pendingSince >= _settleMs;
  }

  void perform() override {
    if (_state == Ok) _before = face().expression();
    const eEmotions showing = mood(_state);
    _state = _pending;
    if (_state == Ok) {
      if (face().expression() == showing)  // unless something else changed it meanwhile
        face().setEyeExpression(_before);
    } else {
      face().setEyeExpression(mood(_state));
    }
  }

private:
  static eEmotions mood(Light s) { return s == Bright ? Focused : s == Dark ? Tired : Normal; }

  const int *_light = nullptr;
  int _bright = 800;
  int _dark = 100;
  uint32_t _settleMs = 500;
  Light _state = Ok;
  Light _pending = Ok;
  unsigned long _pendingSince = 0;
  eEmotions _before = Normal;
};

#endif
