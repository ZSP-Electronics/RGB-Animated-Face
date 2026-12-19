#ifndef NIGHT_MODE_H
#define NIGHT_MODE_H

// The robot keeps the night: from setNight() start hour (default 22) to its end hour (default
// 7) it sleeps with its eyes dimmed to setNightColor() (default dark grey), and in the morning
// it wakes up to the expression and eye colours it had. An example interaction:
// #include <interactions/ex/NightMode.h> in the sketch.
//
//   int hour = -1;             // 0..23 from an RTC or NTP, updated by the sketch; -1 unknown
//   NightMode night;
//   interactions.add(night).attach(&hour);
//
// It only acts when night starts and ends, so the sketch (or WakeOnVoice) can still wake it
// in the night; it does not put it back to sleep until the next night.

#include "../InteractionBase.h"

class NightMode : public InteractionBase {
public:
  NightMode &attach(const int *hour) {
    _hour = hour;
    return *this;
  }

  // Night from start hour to end hour, 0..23 (default 22 to 7). start == end: never.
  NightMode &setNight(uint8_t start, uint8_t end) {
    _start = start % 24;
    _end = end % 24;
    return *this;
  }
  // The eye colour at night (default 0x4208, dark grey).
  NightMode &setNightColor(uint16_t color) {
    _nightColor = color;
    return *this;
  }

  bool night() const { return _night; }

protected:
  bool check() override {
    if (!_hour || *_hour < 0 || *_hour > 23) return false;
    return isNight(*_hour) != _night;
  }

  void perform() override {
    if (!_night) {  // good night
      _night = true;
      _before = face().expression();
      _colors[LEFT] = face().eyeColor(LEFT);
      _colors[RIGHT] = face().eyeColor(RIGHT);
      face().setEyeExpression(Sleep);
      face().setEyeColor(_nightColor);
    } else {  // good morning
      _night = false;
      face().setEyeColor(_colors[LEFT], _colors[RIGHT]);
      if (face().expression() == Sleep) face().setEyeExpression(_before);
    }
  }

private:
  bool isNight(int h) const {
    if (_start == _end) return false;
    return _start > _end ? (h >= _start || h < _end) : (h >= _start && h < _end);
  }

  const int *_hour = nullptr;
  uint8_t _start = 22;
  uint8_t _end = 7;
  uint16_t _nightColor = 0x4208;
  bool _night = false;
  FaceGradient _colors[2] = {FaceGradient::solid(WHITE), FaceGradient::solid(WHITE)};
  eEmotions _before = Normal;
};

#endif
