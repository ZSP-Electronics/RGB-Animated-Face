#ifndef LOOK_WHERE_TURNING_H
#define LOOK_WHERE_TURNING_H

// The eyes lead a turn: while the robot turns left or right faster than setRate() degrees per
// second (default 60), it looks the way it is turning, and setHoldTime() (default 600 ms)
// after the turn ends it looks ahead again. An example interaction:
// #include <interactions/ex/LookWhereTurning.h> in the sketch.
//
//   FaceIMU imu;
//   LookWhereTurning turning;
//   interactions.add(turning).attach(&imu);
//
// The turn is the rotation about FaceIMU's y axis (up): positive gy looks right (E), negative
// left (W). If yours looks the wrong way, setReverse(true).

#include "../InteractionBase.h"

class LookWhereTurning : public InteractionBase {
public:
  LookWhereTurning &attach(const FaceIMU *imu) {
    _imu = imu;
    _seen = imu ? imu->samples : 0;
    return *this;
  }

  // The turn rate that counts, in degrees per second (default 60).
  LookWhereTurning &setRate(float dps) {
    _rate = dps;
    return *this;
  }
  // How long it keeps looking after the turn, in ms (default 600).
  LookWhereTurning &setHoldTime(uint32_t ms) {
    _holdMs = ms;
    return *this;
  }
  // Look the other way (default false).
  LookWhereTurning &setReverse(bool on) {
    _reverse = on;
    return *this;
  }

  cardinal_direction looking() const { return _dir; }  // C: straight ahead

protected:
  bool check() override {
    if (_imu && _imu->samples != _seen) {
      _seen = _imu->samples;
      const float g = _reverse ? -_imu->gy : _imu->gy;
      if (g > _rate || g < -_rate) {
        _want = g > 0 ? E : W;
        _lastTurn = now();
      }
    }
    if (_want != C && now() - _lastTurn > _holdMs) _want = C;  // the turn is over
    return _want != _dir;
  }

  void perform() override {
    _dir = _want;
    face().setPosition(_dir);
  }

private:
  const FaceIMU *_imu = nullptr;
  uint16_t _seen = 0;
  float _rate = 60.0f;
  uint32_t _holdMs = 600;
  bool _reverse = false;
  unsigned long _lastTurn = 0;
  cardinal_direction _dir = C;
  cardinal_direction _want = C;
};

#endif
