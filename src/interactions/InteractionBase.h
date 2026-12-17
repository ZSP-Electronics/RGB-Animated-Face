#ifndef INTERACTION_BASE_H
#define INTERACTION_BASE_H

// Base class for an interaction: an "if" and an action, run by the face every frame.
//
//   class WakeOnVoice : public InteractionBase {
//   public:
//     WakeOnVoice &attach(const SharedValue<int> *level) { _level = level; return *this; }
//   protected:
//     bool check() override { return _level && _level->get() > 600; }   // the if
//     void perform() override { face().setEyeExpression(Happy); }       // the action
//   private:
//     const SharedValue<int> *_level = nullptr;
//   };
//
// Each interaction declares its own attach() taking the SharedValues it needs (see
// SharedValue.h), so its inputs are always lock-protected, and a wrong one is a compile
// error. check() and perform() run in the task that calls face.tick(), so they may use the
// face freely (its public API: expressions, colours, mouth, blinkEyes(), eyeAt(), ...).
// Keep them short: they run inside the frame.

#include "../RGBRoboFace.h"
#include "SharedValue.h"

class InteractionList;

class InteractionBase {
public:
  InteractionBase() {}
  // Leaves the list it is in, so an interaction may be destroyed while added.
  virtual ~InteractionBase();
  InteractionBase(const InteractionBase &) = delete;
  InteractionBase &operator=(const InteractionBase &) = delete;

  // isEnabled(true / false) switches an interaction on or off in one line. Off, it stays in
  // the list with its inputs but is skipped. Safe from any task or interrupt, at any time.
  //   eyeTouch.isEnabled(false);                                  // while running
  //   interactions.add(eyeTouch).attach(&touch).isEnabled(false); // added, but starts off
  InteractionBase &isEnabled(bool on) {
    _enabled.set(on);
    return *this;
  }
  bool isEnabled() const { return _enabled.get(); }  // no argument: is it on?

  // In an Interactions list (add() succeeded and it has not been removed).
  bool added() const { return _list != nullptr; }

protected:
  virtual bool check() = 0;   // true: run perform() this frame
  virtual void perform() = 0;

  // Only valid inside check() / perform().
  RGBroboFace &face() { return *_face; }
  unsigned long now() const { return _now; }  // millis() of this frame

private:
  friend class InteractionList;
  InteractionList *_list = nullptr;
  RGBroboFace *_face = nullptr;
  FaceFlag _enabled{true};
  unsigned long _now = 0;
};

#endif
