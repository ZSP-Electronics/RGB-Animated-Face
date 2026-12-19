#ifndef LOOK_AT_FINGER_H
#define LOOK_AT_FINGER_H

// The eyes follow a finger: while the screen is touched they look towards it (up, down, left,
// right or a diagonal), and when the finger lifts they look straight ahead again. An example
// interaction: #include <interactions/ex/LookAtFinger.h> in the sketch.
//
//   FaceTouch touch;
//   LookAtFinger lookAtFinger;
//   interactions.add(lookAtFinger).attach(&touch);
//
// A finger within setDeadZone() pixels (default 20) of the middle of the eyes, sideways or
// up and down, counts as straight ahead in that direction. How far the eyes move is the
// face's setPositionDistance(). The face's own curiosity (setCuriosity) moves the eyes too:
// turn it off if the two fight.

#include "../InteractionBase.h"

class LookAtFinger : public InteractionBase {
public:
  LookAtFinger &attach(const FaceTouch *touch) {
    _touch = touch;
    return *this;
  }

  // How far from the middle of the eyes a finger must be to look that way, in pixels
  // (default 20).
  LookAtFinger &setDeadZone(int px) {
    _dead = px < 0 ? 0 : px;
    return *this;
  }

  cardinal_direction looking() const { return _dir; }  // C: straight ahead

protected:
  bool check() override {
    if (!_touch) return false;
    _want = _touch->pressed ? toward(_touch->x, _touch->y) : C;
    return _want != _dir;
  }

  void perform() override {
    _dir = _want;
    face().setPosition(_dir);
  }

private:
  // The direction from the middle of the eyes to (x, y), in screen terms. The face's N moves
  // the eyes down the screen and S up, so "up" here is S.
  cardinal_direction toward(int x, int y) {
    const FaceRect l = face().eyeBounds(LEFT), r = face().eyeBounds(RIGHT);
    const int dx = x - (l.x + r.x + r.w) / 2;
    const int dy = y - (l.y + l.h / 2);
    const int h = dx > _dead ? 1 : dx < -_dead ? -1 : 0;   // right / left
    const int v = dy < -_dead ? 1 : dy > _dead ? -1 : 0;   // up / down
    if (v > 0) return h > 0 ? SE : h < 0 ? SW : S;          // up
    if (v < 0) return h > 0 ? NE : h < 0 ? NW : N;          // down
    return h > 0 ? E : h < 0 ? W : C;
  }

  const FaceTouch *_touch = nullptr;
  int _dead = 20;
  cardinal_direction _dir = C;
  cardinal_direction _want = C;
};

#endif
