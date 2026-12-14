#ifndef EYE_TOUCH_BLINK_H
#define EYE_TOUCH_BLINK_H

// Touch an eye and it blinks.
//
// A Down touch on (or within `margin` pixels of) an eye blinks that eye and fires the callback
// with the eye: LEFT or RIGHT. Touches elsewhere are left for other interactions.
//
// activate(arg) blinks without a touch: LEFT, RIGHT, or -1 (the default) for both eyes.

#include "InteractionBase.h"

class EyeTouchBlink : public InteractionBase {
public:
  static constexpr const char *NAME = "eye_touch_blink";

  EyeTouchBlink() : InteractionBase(NAME) {}

  // How far outside an eye a touch still counts, in pixels (default 20).
  void setMargin(int px) { _margin = px < 0 ? 0 : px; }
  int margin() const { return _margin; }

  // Blink both eyes whichever one was touched (default: only the touched eye).
  void setBlinkBoth(bool both) { _both = both; }

protected:
  bool onTouch(const TouchInput &t) override;
  bool onActivate(int arg) override;

private:
  int _margin = 20;
  bool _both = false;
};

#endif
