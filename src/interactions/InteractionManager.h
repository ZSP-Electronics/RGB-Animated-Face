#ifndef INTERACTION_MANAGER_H
#define INTERACTION_MANAGER_H

// Holds the interactions for one face and routes input to them.
//
//   RGBroboFace face;
//   InteractionManager interactions(face);
//   EyeTouchBlink eyeTouch;
//   interactions.add(eyeTouch);
//
//   // when the touch panel reports something (coordinates relative to the face):
//   interactions.touch(TouchInput::Down, x, y);
//   // once per loop:
//   interactions.update(millis());
//
// The list is linked through the interactions themselves: nothing is allocated, and an
// interaction must outlive its place in the list (its destructor removes it).

#include "InteractionBase.h"

class InteractionManager {
public:
  explicit InteractionManager(RGBroboFace &face) : _face(face) {}
  ~InteractionManager();  // detaches every interaction

  InteractionManager(const InteractionManager &) = delete;
  InteractionManager &operator=(const InteractionManager &) = delete;

  RGBroboFace &face() { return _face; }

  // Append to the list (input is offered in the order added). False if it is already in
  // this or another manager.
  bool add(InteractionBase &interaction);
  bool remove(InteractionBase &interaction);
  void clear();

  uint8_t count() const;
  InteractionBase *at(uint8_t index) const;  // nullptr past the end
  InteractionBase *find(const char *name) const;

  // Offer a touch to each enabled interaction in order until one handles it. The one that
  // handles a Down captures the finger: the Move and Up events that follow go to it alone.
  // True if something handled it.
  bool touch(const TouchInput &t);
  bool touch(TouchInput::Type type, int x, int y) { return touch(TouchInput{type, x, y}); }

  // Run onUpdate() of every enabled interaction. Call once per loop / UI frame.
  void update(uint32_t nowMs);

  // Activate an interaction by name. False if there is none, or it declined.
  bool activate(const char *name, int arg = -1);

private:
  RGBroboFace &_face;
  InteractionBase *_head = nullptr;
  InteractionBase *_captured = nullptr;  // has the finger since its Down
};

#endif
