#ifndef INTERACTION_BASE_H
#define INTERACTION_BASE_H

// Base class for an interaction: something the face does in response to an input (a touch,
// a timer, a call from the sketch) that is not part of every face, so it lives here instead
// of in Animated_Face / RGBroboFace.
//
// To make one:
//   1. Derive from InteractionBase and pass a unique name to its constructor.
//   2. Override the hooks you need: onTouch(), onUpdate(), onActivate(), onAttach(), onDetach().
//      Each one only runs while the interaction is enabled and added to an InteractionManager.
//   3. Use the protected helpers (face(), eyeAt(), blinkEyes(), notify(), ...) to read and
//      move the face. They are the only route into the face's internals.
//   4. Add it to an InteractionManager with add(). The manager calls the hooks.
// See EyeTouchBlink for a complete example.

#include <Arduino.h>
#include "../RGBRoboFace.h"

class InteractionManager;

// A touch in face coordinates: (0, 0) is the top-left of the area the face renders into.
struct TouchInput {
  enum Type : uint8_t { Down, Move, Up };
  Type type;
  int x;
  int y;
};

class InteractionBase {
public:
  // Called by notify(): `source` is the interaction that fired, `arg` is interaction-specific
  // (EyeTouchBlink passes the eye that was tapped).
  using Callback = void (*)(InteractionBase &source, int arg, void *ctx);

  // `name` must outlive the interaction (a string literal is fine). Used by find()/activate().
  explicit InteractionBase(const char *name) : _name(name) {}
  virtual ~InteractionBase();  // removes itself from its manager

  InteractionBase(const InteractionBase &) = delete;
  InteractionBase &operator=(const InteractionBase &) = delete;

  const char *name() const { return _name; }

  // Disabled interactions stay in the list but receive nothing and cannot be activated.
  void setEnabled(bool on) { _enabled = on; }
  bool enabled() const { return _enabled; }

  // True once added to an InteractionManager (and so bound to a face).
  bool attached() const { return _face != nullptr; }

  void setCallback(Callback fn, void *ctx = nullptr) {
    _callback = fn;
    _callbackCtx = ctx;
  }

  // Trigger the interaction from code instead of from its usual input. `arg` means whatever
  // the interaction says it means; -1 is "no argument". False if disabled, not attached, or
  // the interaction declined.
  bool activate(int arg = -1);

protected:
  //*********************************************************************************************
  //  HOOKS: override what the interaction needs
  //*********************************************************************************************
  virtual void onAttach() {}                                 // just added to a manager
  virtual void onDetach() {}                                 // about to be removed
  virtual bool onTouch(const TouchInput &) { return false; } // true = handled, stop dispatch
  virtual void onUpdate(uint32_t /*nowMs*/) {}               // once per manager update()
  virtual bool onActivate(int /*arg*/) { return false; }     // see activate()

  //*********************************************************************************************
  //  HELPERS: only valid while attached()
  //*********************************************************************************************
  RGBroboFace &face() { return *_face; }
  const RGBroboFace &face() const { return *_face; }

  // Fire the callback, if one is set.
  void notify(int arg);

  // Eye geometry, in face coordinates. side is LEFT or RIGHT.
  bool hasEye(int side) const;  // false for RIGHT on a one-eyed face
  // The eye's box at its full open height, centred where the eye is now, so it does not
  // shrink while the eye blinks or a lid covers part of it.
  void eyeBounds(int side, int &x, int &y, int &w, int &h) const;
  // Which eye is at (x, y): LEFT, RIGHT or -1. The hit box is eyeBounds() grown by `margin`;
  // where the two overlap the nearer eye wins.
  int eyeAt(int x, int y, int margin = 0) const;

  // Eye animation.
  bool eyeBlinking(int side) const;
  void blinkEyes(bool left, bool right);  // close, then reopen
  void closeEyes(bool left, bool right);  // stay shut until openEyes()
  void openEyes(bool left, bool right);

private:
  friend class InteractionManager;
  const char *_name;
  bool _enabled = true;
  RGBroboFace *_face = nullptr;
  InteractionManager *_owner = nullptr;
  InteractionBase *_next = nullptr;  // the manager's list is linked through the interactions
  Callback _callback = nullptr;
  void *_callbackCtx = nullptr;
};

#endif
