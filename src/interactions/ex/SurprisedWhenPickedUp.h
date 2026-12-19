#ifndef SURPRISED_WHEN_PICKED_UP_H
#define SURPRISED_WHEN_PICKED_UP_H

// Pick the robot up and it is surprised: after resting still for setRestTime() (default 1 s),
// a jolt of more than setJolt() g (default 0.35) turns it Surprised for setSurprisedTime()
// (default 1.5 s), then it goes back to the expression it had. Read from an IMU. An example
// interaction: #include <interactions/ex/SurprisedWhenPickedUp.h> in the sketch.
//
//   FaceIMU imu;
//   SurprisedWhenPickedUp pickedUp;
//   interactions.add(pickedUp).attach(&imu);
//
// "Still" is within setStillness() g of gravity's 1 g (default 0.1). Only the first jolt
// after resting counts, so carrying it around does not keep surprising it.

#include "../InteractionBase.h"

class SurprisedWhenPickedUp : public InteractionBase {
public:
  SurprisedWhenPickedUp &attach(const FaceIMU *imu) {
    _imu = imu;
    _seen = imu ? imu->samples : 0;  // samples before this are not ours
    _still = false;
    return *this;
  }

  // How long it must rest still first, in ms (default 1 s).
  SurprisedWhenPickedUp &setRestTime(uint32_t ms) {
    _restMs = ms;
    return *this;
  }
  // The jolt that counts as being picked up, in g away from 1 g (default 0.35).
  SurprisedWhenPickedUp &setJolt(float g) {
    _joltG = g;
    return *this;
  }
  // How close to 1 g counts as still, in g (default 0.1).
  SurprisedWhenPickedUp &setStillness(float g) {
    _stillG = g;
    return *this;
  }
  // How long it stays surprised, in ms (default 1.5 s).
  SurprisedWhenPickedUp &setSurprisedTime(uint32_t ms) {
    _surprisedMs = ms;
    return *this;
  }

  bool resting() const { return _still && _restedEnough; }
  bool surprised() const { return _surprised; }

protected:
  bool check() override {
    readIMU();
    if (_surprised) return (long)(now() - _until) >= 0;
    return _jolted;
  }

  void perform() override {
    if (!_surprised) {  // up we go
      _jolted = false;
      _surprised = true;
      _before = face().expression();
      _until = now() + _surprisedMs;
      face().setEyeExpression(Surprised);
    } else {  // over it
      _surprised = false;
      if (face().expression() == Surprised)  // unless something else changed it meanwhile
        face().setEyeExpression(_before);
    }
  }

private:
  void readIMU() {
    if (!_imu || _imu->samples == _seen) {
      _restedEnough = _still && now() - _stillSince >= _restMs;
      return;
    }
    _seen = _imu->samples;
    float off = _imu->accel() - 1.0f;  // gravity alone reads 1 g
    if (off < 0) off = -off;
    if (off <= _stillG) {
      if (!_still) {
        _still = true;
        _stillSince = now();
      }
    } else {
      if (off > _joltG && _still && now() - _stillSince >= _restMs && !_surprised)
        _jolted = true;  // a jolt straight after resting
      _still = false;
    }
    _restedEnough = _still && now() - _stillSince >= _restMs;
  }

  const FaceIMU *_imu = nullptr;
  uint16_t _seen = 0;
  bool _still = false;
  bool _restedEnough = false;
  unsigned long _stillSince = 0;
  bool _jolted = false;
  uint32_t _restMs = 1000;
  float _joltG = 0.35f;
  float _stillG = 0.1f;
  uint32_t _surprisedMs = 1500;
  bool _surprised = false;
  unsigned long _until = 0;
  eEmotions _before = Normal;
};

#endif
