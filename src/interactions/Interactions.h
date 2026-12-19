#ifndef INTERACTIONS_H
#define INTERACTIONS_H

// The face's interactions: a fixed-size list the face runs every frame.
//
//   RGBroboFace face;
//   Interactions<4> interactions(face);   // room for 4
//   SharedTouch touch;                     // values the sketch shares (SharedValue.h)
//   EyeTouchBlink eyeTouch;
//
//   void setup() {
//     interactions.add(eyeTouch).attach(&touch);
//   }
//   void loop() {
//     if (panelTouched) touch.press(x, y); else touch.release();   // any task or ISR
//     face.tick();                                                 // runs the interactions
//   }
//
// Each frame, before the face moves, tick() runs `if (check()) perform();` for every enabled
// interaction, in the order they were added (one added while a frame runs may take the
// place of one removed during it). add(), remove() and clear() may be called at
// any time from any task (not from an interrupt): they wait for a running frame to finish,
// so once remove() returns the interaction is no longer used and may be destroyed.
// Interactions of your own work the same way: derive from InteractionBase (see there).

#include "InteractionBase.h"
#include "FaceLock.h"

class InteractionList : public FaceFrameHook {
public:
  ~InteractionList();
  InteractionList(const InteractionList &) = delete;
  InteractionList &operator=(const InteractionList &) = delete;

  // Adds i and returns it, so its attach() can follow: add(x).attach(&value).
  // When the list is full, or i is already in a list, i is not added: check i.added().
  template <class T>
  T &add(T &i) {
    addItem(i);
    return i;
  }
  bool remove(InteractionBase &i);  // false if i was not in this list
  void clear();

  int count() const;
  int capacity() const { return _cap; }
  bool contains(const InteractionBase &i) const;

protected:
  InteractionList(RGBroboFace &face, InteractionBase **slots, uint8_t capacity);

private:
  bool addItem(InteractionBase &i);
  void onFrame(unsigned long now) override;  // called by face.tick()
  void compact();

  RGBroboFace &_face;
  InteractionBase **_slots;
  uint8_t _cap;
  uint8_t _count = 0;
  bool _running = false;  // inside onFrame(): removals leave holes, closed afterwards
  bool _holes = false;
  mutable FaceMutex _mutex;
};

// The list, with room for N interactions (no heap).
template <uint8_t N>
class Interactions : public InteractionList {
  static_assert(N > 0, "Interactions<N> needs room for at least one");

public:
  explicit Interactions(RGBroboFace &face) : InteractionList(face, _storage, N) {}

private:
  InteractionBase *_storage[N];
};

//*********************************************************************************************
//  EXAMPLE INTERACTIONS (ex/)
//*********************************************************************************************
// Included here so a sketch does not have to. Each header only declares its class: nothing
// is created or added until the sketch makes one and add()s it.
//
// 1 includes an example, 0 leaves it out. Change it here, or override it without editing the
// library: #define it before including Interactions.h in the sketch, or pass it as a build
// flag (PlatformIO: build_flags = -D INTERACTION_SADNESS_AFTER_EYE_TOUCH=0).
#ifndef INTERACTION_EYE_TOUCH_BLINK
#define INTERACTION_EYE_TOUCH_BLINK 1          // touch an eye and it blinks
#endif
#ifndef INTERACTION_ANGER_AFTER_EYE_TOUCH
#define INTERACTION_ANGER_AFTER_EYE_TOUCH 1    // too many eye touches: angry, shaking
#endif
#ifndef INTERACTION_SADNESS_AFTER_EYE_TOUCH
#define INTERACTION_SADNESS_AFTER_EYE_TOUCH 1  // too many eye touches: sad, crying
#endif
#ifndef INTERACTION_EMOTION_COLOR
#define INTERACTION_EMOTION_COLOR 1            // eye colour follows the emotion
#endif

#if INTERACTION_EYE_TOUCH_BLINK
#include "ex/EyeTouchBlink.h"
#endif
#if INTERACTION_ANGER_AFTER_EYE_TOUCH
#include "ex/AngerAfterEyeTouch.h"
#endif
#if INTERACTION_SADNESS_AFTER_EYE_TOUCH
#include "ex/SadnessAfterEyeTouch.h"
#endif
#if INTERACTION_EMOTION_COLOR
#include "ex/EmotionColor.h"
#endif

#endif
