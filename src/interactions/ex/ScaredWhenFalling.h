#ifndef SCARED_WHEN_FALLING_H
#define SCARED_WHEN_FALLING_H

// Drop the robot and it is scared: in free fall an IMU reads almost no acceleration, so when
// the total stays below setFallG() (default 0.3 g) for setFallTime() (default 50 ms), the face
// turns Surprised and shakes hard, for setScaredTime() (default 2 s), then goes back to the
// expression it had. An example interaction:
// #include <interactions/ex/ScaredWhenFalling.h> in the sketch.
//
//   FaceIMU imu;
//   ScaredWhenFalling falling;
//   interactions.add(falling).attach(&imu);

#include "../InteractionBase.h"

class ScaredWhenFalling : public InteractionBase {
public:
  ScaredWhenFalling &attach(const FaceIMU *imu) {
    _imu = imu;
    _seen = imu ? imu->samples : 0;  // samples before this are not ours
    _falling = false;
    return *this;
  }

  // Below this total acceleration it is falling, in g (default 0.3).
  ScaredWhenFalling &setFallG(float g) {
    _fallG = g;
    return *this;
  }
  // How long it must fall first, in ms (default 50; 0 = the first falling sample).
  ScaredWhenFalling &setFallTime(uint32_t ms) {
    _fallMs = ms;
    return *this;
  }
  // How long it stays scared, in ms (default 2 s).
  ScaredWhenFalling &setScaredTime(uint32_t ms) {
    _scaredMs = ms;
    return *this;
  }
  // The shake: how long and how far, see Animated_Face::shake() (default 1 s, 8 px).
  ScaredWhenFalling &setShake(uint16_t ms, uint8_t px) {
    _shakeMs = ms;
    _shakePx = px;
    return *this;
  }

  bool falling() const { return _falling; }
  bool scared() const { return _scared; }

protected:
  bool check() override {
    if (_imu && _imu->samples != _seen) {
      _seen = _imu->samples;
      if (_imu->accel() < _fallG) {
        if (!_falling) {
          _falling = true;
          _fallStart = now();
        }
      } else {
        _falling = false;
      }
    }
    if (_scared) return (long)(now() - _until) >= 0;
    return _falling && now() - _fallStart >= _fallMs;
  }

  void perform() override {
    if (!_scared) {  // aaah
      _scared = true;
      _before = face().expression();
      _until = now() + _scaredMs;
      face().setEyeExpression(Surprised);
      face().shake(_shakeMs, _shakePx);
    } else if (!_falling) {  // landed, and calmed down
      _scared = false;
      if (face().expression() == Surprised)  // unless something else changed it meanwhile
        face().setEyeExpression(_before);
    }
  }

private:
  const FaceIMU *_imu = nullptr;
  uint16_t _seen = 0;
  bool _falling = false;
  unsigned long _fallStart = 0;
  float _fallG = 0.3f;
  uint32_t _fallMs = 50;
  uint32_t _scaredMs = 2000;
  uint16_t _shakeMs = 1000;
  uint8_t _shakePx = 8;
  bool _scared = false;
  unsigned long _until = 0;
  eEmotions _before = Normal;
};

#endif
