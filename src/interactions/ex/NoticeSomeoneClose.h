#ifndef NOTICE_SOMEONE_CLOSE_H
#define NOTICE_SOMEONE_CLOSE_H

// The robot notices people: when a distance sensor reads closer than setNear() (default 300)
// it turns setNearExpression() (default Happy). When they go further than setFar() (default
// 500) it goes back to the expression it had and looks around for them: left, right, then
// ahead again. Units are the sensor's (mm, cm, ...). An example interaction:
// #include <interactions/ex/NoticeSomeoneClose.h> in the sketch.
//
//   int distance;              // e.g. mm from a time-of-flight sensor, updated before tick()
//   NoticeSomeoneClose notice;
//   interactions.add(notice).attach(&distance);
//
// Readings of 0 or less are taken as "nothing measured" and ignored.

#include "../InteractionBase.h"

class NoticeSomeoneClose : public InteractionBase {
public:
  NoticeSomeoneClose &attach(const int *distance) {
    _distance = distance;
    return *this;
  }

  // Closer than this: someone is here (default 300).
  NoticeSomeoneClose &setNear(int d) {
    _near = d;
    return *this;
  }
  // Further than this: they left (default 500).
  NoticeSomeoneClose &setFar(int d) {
    _far = d;
    return *this;
  }
  // The expression for someone close (default Happy).
  NoticeSomeoneClose &setNearExpression(eEmotions e) {
    _nearMood = e;
    return *this;
  }
  // How long each glance lasts when looking around, in ms (default 500).
  NoticeSomeoneClose &setGlanceTime(uint32_t ms) {
    _glanceMs = ms;
    return *this;
  }

  bool someoneClose() const { return _close; }
  bool lookingAround() const { return _step > 0; }

protected:
  bool check() override {
    if (_distance && *_distance > 0) {
      const int d = *_distance;
      if (!_close && d < _near) return true;  // someone came close
      if (_close && d > _far) return true;    // they left
    }
    return _step > 0 && now() - _stepAt >= _glanceMs;  // the next glance
  }

  void perform() override {
    const int d = _distance ? *_distance : 0;
    if (!_close && d > 0 && d < _near) {  // hello
      _close = true;
      if (_step > 0) face().setPosition(C);
      _step = 0;
      _before = face().expression();
      face().setEyeExpression(_nearMood);
    } else if (_close && d > _far) {  // where did they go?
      _close = false;
      if (face().expression() == _nearMood)  // unless something else changed it meanwhile
        face().setEyeExpression(_before);
      glance(1);
    } else if (_step > 0) {
      glance(_step + 1);
    }
  }

private:
  void glance(uint8_t step) {  // 1 left, 2 right, then ahead and done
    static const cardinal_direction dirs[] = {C, W, E};
    _step = step < 3 ? step : 0;
    _stepAt = now();
    face().setPosition(dirs[_step]);
  }

  const int *_distance = nullptr;
  int _near = 300;
  int _far = 500;
  eEmotions _nearMood = Happy;
  uint32_t _glanceMs = 500;
  bool _close = false;
  uint8_t _step = 0;
  unsigned long _stepAt = 0;
  eEmotions _before = Normal;
};

#endif
