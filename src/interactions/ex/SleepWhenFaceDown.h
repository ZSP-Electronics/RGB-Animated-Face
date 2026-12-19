#ifndef SLEEP_WHEN_FACE_DOWN_H
#define SLEEP_WHEN_FACE_DOWN_H

// Lay the robot on its face and it goes to sleep: screen down for setFaceDownTime()
// (default 3 s), it turns Sleep; turned back over, it wakes up to the expression it had. An
// example interaction: #include <interactions/ex/SleepWhenFaceDown.h> in the sketch.
//
//   FaceIMU imu;
//   SleepWhenFaceDown faceDown;
//   interactions.add(faceDown).attach(&imu);
//
// Screen down means gravity along -z (FaceIMU's z points out of the screen): az below
// setThreshold() g (default -0.7). It counts as turned over once az is above that by 0.2 g.

#include "../InteractionBase.h"

class SleepWhenFaceDown : public InteractionBase {
public:
  SleepWhenFaceDown &attach(const FaceIMU *imu) {
    _imu = imu;
    return *this;
  }

  // How long it must lie face down first, in ms (default 3 s).
  SleepWhenFaceDown &setFaceDownTime(uint32_t ms) {
    _downMs = ms;
    return *this;
  }
  // az below this is face down, in g (default -0.7).
  SleepWhenFaceDown &setThreshold(float g) {
    _threshold = g;
    return *this;
  }

  bool faceDown() const { return _down; }
  bool asleep() const { return _asleep; }

protected:
  bool check() override {
    if (!_imu) return false;
    if (_imu->az < _threshold) {
      if (!_down) {
        _down = true;
        _since = now();
      }
    } else if (_imu->az > _threshold + 0.2f) {
      _down = false;
    }
    if (_asleep) return !_down;
    return _down && now() - _since >= _downMs;
  }

  void perform() override {
    if (!_asleep) {  // lights out
      _asleep = true;
      _before = face().expression();
      face().setEyeExpression(Sleep);
    } else {  // turned over: awake
      _asleep = false;
      if (face().expression() == Sleep)  // unless something else changed it meanwhile
        face().setEyeExpression(_before);
    }
  }

private:
  const FaceIMU *_imu = nullptr;
  uint32_t _downMs = 3000;
  float _threshold = -0.7f;
  bool _down = false;
  unsigned long _since = 0;
  bool _asleep = false;
  eEmotions _before = Normal;
};

#endif
