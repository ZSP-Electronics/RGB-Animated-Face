#ifndef WAKE_ON_VOICE_H
#define WAKE_ON_VOICE_H

// Talk to a sleeping robot and it wakes up: while the face shows Sleep, a sound level above
// setThreshold() (default 150) wakes it to setWakeExpression() (default Normal), with a
// blink. An example interaction: #include <interactions/ex/WakeOnVoice.h> in the sketch.
//
//   int micLevel;              // the sketch updates it before face.tick()
//   WakeOnVoice wake;
//   interactions.add(wake).attach(&micLevel);

#include "../InteractionBase.h"

class WakeOnVoice : public InteractionBase {
public:
  WakeOnVoice &attach(const int *level) {
    _level = level;
    return *this;
  }

  // The sound level that wakes it (default 150).
  WakeOnVoice &setThreshold(int level) {
    _threshold = level;
    return *this;
  }
  // The expression it wakes up to (default Normal).
  WakeOnVoice &setWakeExpression(eEmotions e) {
    _wake = e;
    return *this;
  }

protected:
  bool check() override { return _level && *_level > _threshold && face().expression() == Sleep; }

  void perform() override {
    face().setEyeExpression(_wake);
    face().blinkEyes();
  }

private:
  const int *_level = nullptr;
  int _threshold = 150;
  eEmotions _wake = Normal;
};

#endif
