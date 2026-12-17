#ifndef SHARED_VALUE_H
#define SHARED_VALUE_H

// A value the sketch shares with an interaction: the sketch writes it (from any task, or an
// interrupt), the face reads it when it runs the interactions. Every read and write holds a
// lock, so the face never sees half of an update: a TouchState's x from one touch and y
// from the next, say. Interactions only accept SharedValues in attach(), so nothing can be
// passed in unprotected.
//
//   SharedValue<int> micLevel;
//   micLevel.set(analogRead(MIC_PIN));   // any task or ISR
//   int level = micLevel.get();          // inside an interaction
//
// Keep T small and plain (numbers, small structs): it is copied while the lock is held.

#include "FaceLock.h"

template <class T>
class SharedValue {
public:
  SharedValue() : _value() {}
  explicit SharedValue(const T &v) : _value(v) {}
  SharedValue(const SharedValue &) = delete;
  SharedValue &operator=(const SharedValue &) = delete;

  void set(const T &v) {
    FaceLockGuard<FaceSpinLock> g(_lock);
    _value = v;
  }

  T get() const {
    FaceLockGuard<FaceSpinLock> g(_lock);
    return _value;
  }

  // Read-modify-write in one locked step: fn(T&) gets the value to change. Keep fn short.
  template <class F>
  void modify(F fn) {
    FaceLockGuard<FaceSpinLock> g(_lock);
    fn(_value);
  }

private:
  mutable FaceSpinLock _lock;
  T _value;
};

// The touch panel, in face coordinates: (0, 0) is the top-left of the area the face renders
// into. `presses` counts every press, so an interaction notices a tap even if the finger
// was down and up again between two frames.
struct TouchState {
  int16_t x;
  int16_t y;
  bool pressed;
  uint16_t presses;
};

// What the touch task (or ISR) updates. press() on each reading while the finger is down,
// release() when it lifts.
class SharedTouch : public SharedValue<TouchState> {
public:
  void press(int x, int y) {
    modify([x, y](TouchState &t) {
      if (!t.pressed) t.presses++;  // a new press
      t.pressed = true;
      t.x = (int16_t)x;
      t.y = (int16_t)y;
    });
  }
  void release() {
    modify([](TouchState &t) { t.pressed = false; });  // x, y stay where the finger lifted
  }
};

#endif
