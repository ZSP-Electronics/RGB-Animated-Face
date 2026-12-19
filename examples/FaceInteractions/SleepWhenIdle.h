#ifndef SLEEP_WHEN_IDLE_H
#define SLEEP_WHEN_IDLE_H

// Falls asleep after setIdleTime() (default 30 s) without a touch, and wakes on the next one.
//
// An interaction of your own, kept in the sketch folder: derive from InteractionBase,
// attach() the values it needs (as pointers), and say when (check) and what (perform).
// face() is the whole face.

#include <interactions/InteractionBase.h>

class SleepWhenIdle : public InteractionBase {
public:
  SleepWhenIdle &attach(const FaceTouch *touch) {
    _touch = touch;
    _seen = touch ? touch->presses : 0;
    return *this;
  }
  SleepWhenIdle &setIdleTime(uint32_t ms) {
    _idleMs = ms;
    return *this;
  }

protected:
  bool check() override {
    if (!_touch) return false;
    if (_touch->presses != _seen) {  // touched: awake again (if asleep), restart the clock
      _seen = _touch->presses;
      _lastTouch = now();
      return face().expression() == Sleep;
    }
    return face().expression() != Sleep && now() - _lastTouch > _idleMs;
  }
  void perform() override { face().setEyeExpression(face().expression() == Sleep ? Normal : Sleep); }

private:
  const FaceTouch *_touch = nullptr;
  uint16_t _seen = 0;
  unsigned long _lastTouch = 0;
  uint32_t _idleMs = 30000;
};

#endif
