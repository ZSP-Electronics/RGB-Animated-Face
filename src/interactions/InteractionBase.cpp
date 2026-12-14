#include "InteractionBase.h"
#include "InteractionManager.h"

InteractionBase::~InteractionBase() {
  if (_owner) _owner->remove(*this);
}

bool InteractionBase::activate(int arg) {
  if (!_enabled || !_face) return false;
  return onActivate(arg);
}

void InteractionBase::notify(int arg) {
  if (_callback) _callback(*this, arg, _callbackCtx);
}

// The helpers below read Animated_Face's private state; Animated_Face declares InteractionBase
// a friend for exactly this. Subclasses get the access only through these functions.

bool InteractionBase::hasEye(int side) const {
  const Animated_Face &f = *_face;
  if (side == LEFT) return true;
  return side == RIGHT && !f.cyclops;
}

void InteractionBase::eyeBounds(int side, int &x, int &y, int &w, int &h) const {
  const Animated_Face &f = *_face;
  const eyes &e = f._eyes[side];
  const int openH = f._eyes[side == LEFT ? LEFT_DEFAULT : RIGHT_DEFAULT].height;
  x = e.cX;
  y = e.cY + e.height / 2 - openH / 2;
  w = e.width;
  h = openH;
}

int InteractionBase::eyeAt(int x, int y, int margin) const {
  int best = -1;
  int bestDist = 0x7fffffff;
  for (int side = LEFT; side <= RIGHT; side++) {
    if (!hasEye(side)) continue;
    int ex, ey, ew, eh;
    eyeBounds(side, ex, ey, ew, eh);
    if (x < ex - margin || x >= ex + ew + margin || y < ey - margin || y >= ey + eh + margin) continue;
    const int d = abs(x - (ex + ew / 2));
    if (d < bestDist) {
      bestDist = d;
      best = side;
    }
  }
  return best;
}

bool InteractionBase::eyeBlinking(int side) const {
  const Animated_Face &f = *_face;
  return (side == LEFT || side == RIGHT) && f._eyes[side].blinking;
}

void InteractionBase::blinkEyes(bool left, bool right) {
  Animated_Face &f = *_face;
  f.blink(left, right);
}

void InteractionBase::closeEyes(bool left, bool right) {
  Animated_Face &f = *_face;
  f.close(left, right);
}

void InteractionBase::openEyes(bool left, bool right) {
  Animated_Face &f = *_face;
  f.open(left, right);
}
