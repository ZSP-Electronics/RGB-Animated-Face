#ifndef DIZZY_AFTER_SHAKING_H
#define DIZZY_AFTER_SHAKING_H

// Shake the robot for a while and it gets dizzy: after setShakeTime() (default 1 s) of
// continuous shaking, read from an IMU, the face wobbles and turns Confused, stays confused
// for setConfusedTime(), then goes back to the expression it had. A single bump or a turn
// does not do it: the shaking has to keep going. An example interaction:
// #include <interactions/ex/DizzyAfterShaking.h> in the sketch.
//
//   FaceIMU imu;
//   DizzyAfterShaking dizzy;
//   interactions.add(dizzy).attach(&imu);
//   // loop(): imu.update(ax, ay, az, gx, gy, gz); before face.tick()
//
// A sample counts as shaking when the acceleration is more than setAccelThreshold() g away
// from the 1 g of gravity (default 0.8), or it spins faster than setRotationThreshold()
// degrees per second (default 250). Shaking swings back and forth, passing through quiet
// samples, so it counts as continuous until no shaking sample arrives for setGapTime()
// (default 300 ms).

#include "../InteractionBase.h"

class DizzyAfterShaking : public InteractionBase {
public:
  DizzyAfterShaking &attach(const FaceIMU *imu) {
    _imu = imu;
    _seen = imu ? imu->samples : 0;  // samples before this are not ours
    return *this;
  }

  // How long the shaking must go on before it gets dizzy, in ms (default 1 s).
  DizzyAfterShaking &setShakeTime(uint32_t ms) {
    _shakeTimeMs = ms;
    return *this;
  }
  // How long it stays confused, in ms (default 3 s).
  DizzyAfterShaking &setConfusedTime(uint32_t ms) {
    _confusedMs = ms;
    return *this;
  }
  // Acceleration, in g away from 1 g, that counts as shaking (default 0.8).
  DizzyAfterShaking &setAccelThreshold(float g) {
    _accelG = g;
    return *this;
  }
  // Rotation rate, in degrees per second, that counts as shaking (default 250; 0 = ignore).
  DizzyAfterShaking &setRotationThreshold(float dps) {
    _rotationDps = dps;
    return *this;
  }
  // The longest quiet stretch, in ms, that still counts as the same shaking (default 300).
  DizzyAfterShaking &setGapTime(uint32_t ms) {
    _gapMs = ms;
    return *this;
  }
  // The face's wobble: how long and how far, see Animated_Face::shake() (default 800 ms, 5 px).
  DizzyAfterShaking &setWobble(uint16_t ms, uint8_t px) {
    _wobbleMs = ms;
    _wobblePx = px;
    return *this;
  }

  bool shaking() const { return _shaking; }  // being shaken right now
  bool dizzy() const { return _dizzy; }      // showing Confused

protected:
  bool check() override {
    readIMU();
    if (_dizzy) return (long)(now() - _until) >= 0;                // time to recover
    return _shaking && now() - _shakeStart >= _shakeTimeMs;        // shaken long enough
  }

  void perform() override {
    if (!_dizzy) {  // too much shaking
      _dizzy = true;
      _shaking = false;
      _before = face().expression();
      _until = now() + _confusedMs;
      face().setEyeExpression(Confused);
      face().shake(_wobbleMs, _wobblePx);
    } else {  // the world stopped spinning
      _dizzy = false;
      if (face().expression() == Confused)  // unless something else changed it meanwhile
        face().setEyeExpression(_before);
    }
  }

private:
  void readIMU() {
    if (_imu && _imu->samples != _seen) {
      _seen = _imu->samples;
      const float off = _imu->accel() - 1.0f;  // gravity alone reads 1 g
      const bool strong = (off > _accelG || off < -_accelG) ||
                          (_rotationDps > 0 && _imu->rotation() > _rotationDps);
      if (strong && !_dizzy) {
        if (!_shaking) {
          _shaking = true;
          _shakeStart = now();
        }
        _lastStrong = now();
      }
    }
    if (_shaking && now() - _lastStrong > _gapMs) _shaking = false;  // it stopped
  }

  const FaceIMU *_imu = nullptr;
  uint16_t _seen = 0;
  bool _shaking = false;
  unsigned long _shakeStart = 0;
  unsigned long _lastStrong = 0;
  uint32_t _shakeTimeMs = 1000;
  uint32_t _confusedMs = 3000;
  uint32_t _gapMs = 300;
  float _accelG = 0.8f;
  float _rotationDps = 250.0f;
  uint16_t _wobbleMs = 800;
  uint8_t _wobblePx = 5;
  bool _dizzy = false;
  unsigned long _until = 0;
  eEmotions _before = Normal;
};

#endif
