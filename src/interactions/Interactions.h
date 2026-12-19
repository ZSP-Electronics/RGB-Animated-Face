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
// the list). Nothing is locked: call add() from the task that calls face.tick().

#include "InteractionBase.h"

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
    if (!b._added && _count < N) {
      b._added = true;
      b._face = &_face;
      _items[_count++] = &b;
    }
    return i;
  }

  int count() const { return _count; }
  int capacity() const { return N; }

private:
  void onFrame(unsigned long now) override {  // called by face.tick()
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
};

#endif
