#ifndef STARTLED_BY_LOUD_NOISE_H
#define STARTLED_BY_LOUD_NOISE_H

// A sudden bang startles the robot: when the sound level jumps more than setJump() (default
// 120) above its recent average, and is at least setMinLevel() (default 100), it blinks and
// turns Surprised for setStartledTime() (default 1.5 s), then goes back to the expression it
// had. A steady loud sound does not, since the average catches up. An example interaction:
// #include <interactions/ex/StartledByLoudNoise.h> in the sketch.
//
//   int micLevel;              // the sketch updates it before face.tick()
//   StartledByLoudNoise startled;
//   interactions.add(startled).attach(&micLevel);

#include "../InteractionBase.h"

class StartledByLoudNoise : public InteractionBase {
public:
  StartledByLoudNoise &attach(const int *level) {
    _level = level;
    _primed = false;
    return *this;
  }

  // How far above the recent average a sound must jump (default 120).
  StartledByLoudNoise &setJump(int jump) {
    _jump = jump;
    return *this;
  }
  // The quietest sound that can startle it (default 100).
  StartledByLoudNoise &setMinLevel(int level) {
    _min = level;
    return *this;
  }
  // How long it stays startled, in ms (default 1.5 s).
  StartledByLoudNoise &setStartledTime(uint32_t ms) {
    _startledMs = ms;
    return *this;
  }

  bool startled() const { return _startled; }
  int average() const { return (int)_avg; }  // the recent average level

protected:
  bool check() override {
    if (!_level) return false;
    const int l = *_level;
    if (!_primed) {  // the first reading is the average
      _avg = (float)l;
      _primed = true;
    }
    const bool bang = l >= _min && l > _avg + _jump;
    _avg += (l - _avg) / 8;  // follows the level over a few frames
    if (_startled) return (long)(now() - _until) >= 0;
    return bang;
  }

  void perform() override {
    if (!_startled) {  // !
      _startled = true;
      _before = face().expression();
      _until = now() + _startledMs;
      face().setEyeExpression(Surprised);
      face().blinkEyes();
    } else {  // calm again
      _startled = false;
      if (face().expression() == Surprised)  // unless something else changed it meanwhile
        face().setEyeExpression(_before);
    }
  }

private:
  const int *_level = nullptr;
  bool _primed = false;
  float _avg = 0;
  int _jump = 120;
  int _min = 100;
  uint32_t _startledMs = 1500;
  bool _startled = false;
  unsigned long _until = 0;
  eEmotions _before = Normal;
};

#endif
