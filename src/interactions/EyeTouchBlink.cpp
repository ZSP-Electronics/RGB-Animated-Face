#include "EyeTouchBlink.h"

bool EyeTouchBlink::onTouch(const TouchInput &t) {
  if (t.type != TouchInput::Down) return false;
  const int eye = eyeAt(t.x, t.y, _margin);
  if (eye < 0) return false;
  blinkEyes(_both || eye == LEFT, _both || eye == RIGHT);
  notify(eye);
  return true;
}

bool EyeTouchBlink::onActivate(int arg) {
  if (arg != -1 && arg != LEFT && arg != RIGHT) return false;
  blinkEyes(arg != RIGHT, arg != LEFT);
  return true;
}
