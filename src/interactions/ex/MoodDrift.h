#ifndef MOOD_DRIFT_H
#define MOOD_DRIFT_H

// An idle face that feels alive: every so often (a random wait between setInterval() min and
// max, default 20..40 s), if the face shows its home expression (setHome(), default Normal),
// it drifts into a random mood for a few seconds (setMoodTime(), default 3..6 s) and back.
// No inputs. An example interaction: #include <interactions/ex/MoodDrift.h> in the sketch.
//
//   MoodDrift drift;
//   interactions.add(drift);
//
// The moods are Happy, Focused, Skeptic and Excited unless setMoods() picks others. If
// something else changes the expression meanwhile, it leaves it alone.

#include "../InteractionBase.h"

class MoodDrift : public InteractionBase {
public:
  enum { MAX_MOODS = 8 };

  MoodDrift() {
    static const eEmotions defaults[] = {Happy, Focused, Skeptic, Excited};
    setMoods(defaults, 4);
  }

  // The wait between drifts, a random time from min to max, in ms (default 20..40 s).
  MoodDrift &setInterval(uint32_t minMs, uint32_t maxMs) {
    _waitMin = minMs;
    _waitMax = maxMs > minMs ? maxMs : minMs;
    return *this;
  }
  // How long a mood lasts, a random time from min to max, in ms (default 3..6 s).
  MoodDrift &setMoodTime(uint32_t minMs, uint32_t maxMs) {
    _moodMin = minMs;
    _moodMax = maxMs > minMs ? maxMs : minMs;
    return *this;
  }
  // The expression it drifts from and back to (default Normal).
  MoodDrift &setHome(eEmotions e) {
    _home = e;
    return *this;
  }
  // The moods to pick from (up to MAX_MOODS).
  MoodDrift &setMoods(const eEmotions *moods, uint8_t n) {
    _count = n < (uint8_t)MAX_MOODS ? n : (uint8_t)MAX_MOODS;
    for (uint8_t i = 0; i < _count; i++) _moods[i] = moods[i];
    return *this;
  }

  bool drifting() const { return _drifting; }
  eEmotions mood() const { return _mood; }  // the mood it drifted into last

protected:
  bool check() override {
    if (!_scheduled) {  // first frame: start the clock
      _scheduled = true;
      _next = now() + wait(_waitMin, _waitMax);
    }
    return (long)(now() - _next) >= 0;
  }

  void perform() override {
    if (_drifting) {  // back home
      _drifting = false;
      if (face().expression() == _mood) face().setEyeExpression(_home);
      _next = now() + wait(_waitMin, _waitMax);
    } else if (_count && face().expression() == _home) {  // off we go
      _drifting = true;
      _mood = _moods[random(_count)];
      face().setEyeExpression(_mood);
      _next = now() + wait(_moodMin, _moodMax);
    } else {  // busy with something else: try again later
      _next = now() + wait(_waitMin, _waitMax);
    }
  }

private:
  static uint32_t wait(uint32_t mn, uint32_t mx) { return mx > mn ? mn + (uint32_t)random(mx - mn + 1) : mn; }

  eEmotions _moods[MAX_MOODS];
  uint8_t _count = 0;
  uint32_t _waitMin = 20000, _waitMax = 40000;
  uint32_t _moodMin = 3000, _moodMax = 6000;
  eEmotions _home = Normal;
  bool _scheduled = false;
  bool _drifting = false;
  unsigned long _next = 0;
  eEmotions _mood = Normal;
};

#endif
