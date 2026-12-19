#ifndef PET_TO_SLEEP_H
#define PET_TO_SLEEP_H

// Stroke the screen slowly a few times and the robot gets sleepy: after setStrokes() strokes
// (default 3) it turns Tired, and setDrowseTime() later (default 3 s) it falls asleep. It
// stays asleep until something else changes the expression. An example interaction:
// #include <interactions/ex/PetToSleep.h> in the sketch.
//
//   FaceTouch touch;
//   PetToSleep pet;
//   interactions.add(pet).attach(&touch);
//
// A stroke is a press that moves at least setStrokeLength() pixels (default 60) and lasts at
// least setMinStrokeTime() (default 250 ms), so a quick tap or flick does not count. The
// count starts over after setForgetTime() (default 10 s) without a stroke.

#include "../InteractionBase.h"

class PetToSleep : public InteractionBase {
public:
  PetToSleep &attach(const FaceTouch *touch) {
    _touch = touch;
    _seen = touch ? touch->presses : 0;  // presses before this are not ours
    _down = false;
    return *this;
  }

  // Strokes it takes to get sleepy (at least 1; default 3).
  PetToSleep &setStrokes(uint8_t n) {
    _strokes = n ? n : 1;
    return *this;
  }
  // How far a press must move to be a stroke, in pixels (default 60).
  PetToSleep &setStrokeLength(int px) {
    _length = px;
    return *this;
  }
  // How long a press must last to be a stroke, in ms (default 250).
  PetToSleep &setMinStrokeTime(uint32_t ms) {
    _minMs = ms;
    return *this;
  }
  // The count starts over after this long without a stroke, in ms (default 10 s; 0 = never).
  PetToSleep &setForgetTime(uint32_t ms) {
    _forgetMs = ms;
    return *this;
  }
  // How long it stays Tired before it falls asleep, in ms (default 3 s).
  PetToSleep &setDrowseTime(uint32_t ms) {
    _drowseMs = ms;
    return *this;
  }

  uint8_t strokes() const { return _strokes; }  // strokes it takes
  uint8_t count() const { return _count; }      // strokes so far
  bool drowsy() const { return _drowsy; }       // Tired, about to sleep

protected:
  bool check() override {
    readTouch();
    if (_drowsy) return now() - _drowseStart >= _drowseMs;
    return _count >= _strokes;
  }

  void perform() override {
    if (!_drowsy) {  // petted enough: getting sleepy
      _drowsy = true;
      _count = 0;
      _drowseStart = now();
      face().setEyeExpression(Tired);
    } else {  // nodded off
      _drowsy = false;
      if (face().expression() == Tired)  // unless something else changed it meanwhile
        face().setEyeExpression(Sleep);
    }
  }

private:
  void readTouch() {
    if (!_touch) return;
    const FaceTouch &t = *_touch;
    if (t.presses != _seen) {  // a new press (the last one may have ended unseen)
      if (_down) endStroke();
      _seen = t.presses;
      _down = true;
      _moved = 0;
      _lx = t.x;
      _ly = t.y;
      _start = now();
    } else if (_down) {  // still the same press: add up how far it moved
      int dx = t.x - _lx, dy = t.y - _ly;
      _moved += (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
      _lx = t.x;
      _ly = t.y;
    }
    if (_down && !t.pressed) {
      endStroke();
      _down = false;
    }
  }

  void endStroke() {
    if (_moved < _length || now() - _start < _minMs) return;  // a tap or a flick
    if (_drowsy || face().expression() == Sleep) return;        // already sleepy
    if (_count && _forgetMs && now() - _last > _forgetMs) _count = 0;
    _last = now();
    if (_count < 255) _count++;
  }

  const FaceTouch *_touch = nullptr;
  uint16_t _seen = 0;
  bool _down = false;
  long _moved = 0;
  int16_t _lx = 0, _ly = 0;
  unsigned long _start = 0;
  uint8_t _strokes = 3;
  uint8_t _count = 0;
  unsigned long _last = 0;
  int _length = 60;
  uint32_t _minMs = 250;
  uint32_t _forgetMs = 10000;
  uint32_t _drowseMs = 3000;
  bool _drowsy = false;
  unsigned long _drowseStart = 0;
};

#endif
