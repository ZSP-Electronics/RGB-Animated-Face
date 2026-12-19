#ifndef WORRIED_WHEN_TILTED_H
#define WORRIED_WHEN_TILTED_H

// Tip the robot over and it worries: tilted more than setAngle() degrees (default 30) of
// roll or pitch, it turns Worried and looks towards the side that is down (for roll). Once it
// is level again (setAngle() less 5 degrees) it looks ahead and goes back to the expression
// it had. Reads the FaceIMU's roll and pitch, so the sketch must call imu.setOrientation().
// An example interaction: #include <interactions/ex/WorriedWhenTilted.h> in the sketch.
//
//   FaceIMU imu;
//   WorriedWhenTilted tilted;
//   interactions.add(tilted).attach(&imu);
//   // loop(): imu.setOrientation(roll, pitch, yaw);
//
// Positive roll (right side down) looks right (E), negative looks left (W). setLook(false)
// keeps the eyes where they are.

#include "../InteractionBase.h"

class WorriedWhenTilted : public InteractionBase {
public:
  WorriedWhenTilted &attach(const FaceIMU *imu) {
    _imu = imu;
    return *this;
  }

  // The tilt that worries it, in degrees (default 30).
  WorriedWhenTilted &setAngle(float deg) {
    _angle = deg;
    return *this;
  }
  // Look towards the low side (default true).
  WorriedWhenTilted &setLook(bool on) {
    _look = on;
    return *this;
  }

  bool worried() const { return _worried; }

protected:
  bool check() override {
    if (!_imu) return false;
    const float r = _imu->roll, p = _imu->pitch;
    const float ar = r < 0 ? -r : r, ap = p < 0 ? -p : p;
    if (!_worried) {
      _want = ar > _angle || ap > _angle;
    } else {
      const float level = _angle - 5;
      _want = !(ar < level && ap < level);  // stays worried until clearly level
    }
    _wantDir = !_want || !_look ? C : (r > _angle ? E : r < -_angle ? W : _dir);
    return _want != _worried || (_look && _want && _wantDir != _dir);
  }

  void perform() override {
    if (_want && !_worried) {  // tipped
      _worried = true;
      _before = face().expression();
      face().setEyeExpression(Worried);
    } else if (!_want && _worried) {  // level again
      _worried = false;
      if (face().expression() == Worried)  // unless something else changed it meanwhile
        face().setEyeExpression(_before);
    }
    if (_look && _wantDir != _dir) {
      _dir = _wantDir;
      face().setPosition(_dir);
    }
  }

private:
  const FaceIMU *_imu = nullptr;
  float _angle = 30.0f;
  bool _look = true;
  bool _worried = false;
  bool _want = false;
  cardinal_direction _dir = C;
  cardinal_direction _wantDir = C;
  eEmotions _before = Normal;
};

#endif
