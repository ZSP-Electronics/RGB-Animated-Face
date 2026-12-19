#ifndef INTERACTIONS_H
#define INTERACTIONS_H

// The face's interactions: a fixed-size list the face runs every frame.
//
//   #include <RGBRoboFace.h>
//   #include <interactions/Interactions.h>
//   #include <interactions/ex/EyeTouchBlink.h>   // each interaction you want, included yourself
//   #include <interactions/ex/EmotionColor.h>
//
//   RGBroboFace face;
//   Interactions<2> interactions(face);   // room for 2
//   FaceTouch touch;
//   EyeTouchBlink eyeTouch;               // one object for each interaction
//   EmotionColor emotionColor;
//
//   void setup() {
//     interactions.add(eyeTouch).attach(&touch);
//     interactions.add(emotionColor);
//   }
//   void loop() {
//     if (panelTouched) touch.press(x, y); else touch.release();
//     face.tick();                       // runs the interactions, then animates
//   }
//
// Each frame, before the face moves, tick() runs `if (check()) perform();` for every enabled
// interaction, in the order they were added. Interactions are added once and stay; switch
// one off with isEnabled(false). They must live as long as the list (make them globals, like
// the list).
//
// RTOS: the list has a lock (FaceLock.h), held while the face runs the interactions. A task
// other than the one calling face.tick() writes the inputs inside write(), which holds the
// same lock, so an interaction never sees half of an update:
//
//   void touchTask(void *) {             // e.g. a FreeRTOS task reading the touch panel
//     for (;;) {
//       if (readPanel(&x, &y)) interactions.write([&] { touch.press(x, y); });
//       else interactions.write([&] { touch.release(); });
//       vTaskDelay(10);
//     }
//   }
//
// add() and isEnabled() take the lock too. To change the face itself from other tasks as
// well, run the face inside the lock: interactions.write([&] { face.update(); }); then
// interactions.write([&] { face.setEyeExpression(Happy); }) is safe from anywhere. Never call
// write() from an interrupt. On boards without an RTOS the lock does nothing.

#include "InteractionBase.h"
#include "FaceLock.h"

template <uint8_t N>
class Interactions : public FaceFrameHook {
  static_assert(N > 0, "Interactions<N> needs room for at least one");

public:
  explicit Interactions(RGBroboFace &face) : _face(face) { _face.setFrameHook(this); }
  ~Interactions() {
    if (_face.frameHook() == this) _face.setFrameHook(nullptr);
  }
  Interactions(const Interactions &) = delete;
  Interactions &operator=(const Interactions &) = delete;

  // Adds i and returns it, so its attach() can follow: add(x).attach(&value).
  // When the list is full, or i is already in a list, i is not added: check i.added().
  template <class T>
  T &add(T &i) {
    InteractionBase &b = i;
    FaceLockGuard g(_mutex);
    if (!b._added && _count < N) {
      b._added = true;
      b._face = &_face;
      b._lock = &_mutex;
      _items[_count++] = &b;
    }
    return i;
  }

  // Runs fn() holding the list's lock: write the interactions' inputs (or change their
  // settings, or the face) from another task this way.
  //   interactions.write([&] { imu.update(ax, ay, az, gx, gy, gz); });
  template <class F>
  void write(F fn) {
    FaceLockGuard g(_mutex);
    fn();
  }
  // The same lock, by hand. Every lock() needs its unlock().
  void lock() { _mutex.lock(); }
  void unlock() { _mutex.unlock(); }

  int count() const {
    FaceLockGuard g(_mutex);
    return _count;
  }
  int capacity() const { return N; }

private:
  void onFrame(unsigned long now) override {  // called by face.tick()
    FaceLockGuard g(_mutex);
    for (uint8_t k = 0; k < _count; k++) {
      InteractionBase *it = _items[k];
      if (!it->_enabled) continue;
      it->_now = now;
      if (it->check()) it->perform();
    }
  }

  RGBroboFace &_face;
  InteractionBase *_items[N];
  uint8_t _count = 0;
  mutable FaceMutex _mutex;
};

#endif
