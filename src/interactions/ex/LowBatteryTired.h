#ifndef LOW_BATTERY_TIRED_H
#define LOW_BATTERY_TIRED_H

// A flat battery makes a tired robot: below setLow() percent (default 20) it turns Tired and
// its eyes fade to setLowColor() (default a dark red). Charged back above setLow() + 5 it goes
// back to the expression and eye colours it had. An example interaction:
// #include <interactions/ex/LowBatteryTired.h> in the sketch.
//
//   int battery;               // percent, updated by the sketch before face.tick()
//   LowBatteryTired lowBattery;
//   interactions.add(lowBattery).attach(&battery);
//
// Readings below 0 are taken as "unknown" and ignored. EmotionColor also sets eye colours:
// use one or the other, or add EmotionColor first so this one has the last word.

#include "../InteractionBase.h"

class LowBatteryTired : public InteractionBase {
public:
  LowBatteryTired &attach(const int *percent) {
    _percent = percent;
    return *this;
  }

  // Below this percentage the battery is low (default 20).
  LowBatteryTired &setLow(int percent) {
    _low = percent;
    return *this;
  }
  // The eye colour while low (default 0x7800, a dark red).
  LowBatteryTired &setLowColor(uint16_t color) {
    _lowColor = color;
    return *this;
  }

  bool low() const { return _isLow; }

protected:
  bool check() override {
    if (!_percent || *_percent < 0) return false;
    const int p = *_percent;
    return _isLow ? p > _low + 5 : p < _low;
  }

  void perform() override {
    if (!_isLow) {  // running down
      _isLow = true;
      _before = face().expression();
      _colors[LEFT] = face().eyeColor(LEFT);
      _colors[RIGHT] = face().eyeColor(RIGHT);
      face().setEyeExpression(Tired);
      face().setEyeColor(_lowColor);
    } else {  // charged
      _isLow = false;
      face().setEyeColor(_colors[LEFT], _colors[RIGHT]);
      if (face().expression() == Tired)  // unless something else changed it meanwhile
        face().setEyeExpression(_before);
    }
  }

private:
  const int *_percent = nullptr;
  int _low = 20;
  uint16_t _lowColor = 0x7800;
  bool _isLow = false;
  FaceGradient _colors[2] = {FaceGradient::solid(WHITE), FaceGradient::solid(WHITE)};
  eEmotions _before = Normal;
};

#endif
