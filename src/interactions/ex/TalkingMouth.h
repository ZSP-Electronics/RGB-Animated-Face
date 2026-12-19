#ifndef TALKING_MOUTH_H
#define TALKING_MOUTH_H

// The mouth moves with a sound level, so the robot looks like it is speaking: the level is
// mapped from setRange(quiet, loud) (default 0..255) onto how far the mouth opens. Feed it the
// level of the audio it plays (or hears). An example interaction:
// #include <interactions/ex/TalkingMouth.h> in the sketch.
//
//   int speakerLevel;          // the sketch updates it before face.tick()
//   TalkingMouth talking;
//   interactions.add(talking).attach(&speakerLevel).setRange(20, 600);
//
// Needs the mouth (face.addMouth(true)). Only the Neutral mouth opens (see
// Animated_Face::setMouthOpen()), so it shows in expressions with that mouth.

#include "../InteractionBase.h"

class TalkingMouth : public InteractionBase {
public:
  TalkingMouth &attach(const int *level) {
    _level = level;
    return *this;
  }

  // Levels at or below quiet close the mouth; at or above loud open it fully (default 0, 255).
  TalkingMouth &setRange(int quiet, int loud) {
    _quiet = quiet;
    _loud = loud > quiet ? loud : quiet + 1;
    return *this;
  }

  uint8_t open() const { return _open; }  // how far it last opened the mouth, 0..255

protected:
  bool check() override {
    if (!_level) return false;
    const int l = *_level;
    _want = l <= _quiet ? 0 : l >= _loud ? 255 : (uint8_t)((long)(l - _quiet) * 255 / (_loud - _quiet));
    return _want != _open;
  }

  void perform() override {
    _open = _want;
    face().setMouthOpen(_open);
  }

private:
  const int *_level = nullptr;
  int _quiet = 0;
  int _loud = 255;
  uint8_t _open = 0;
  uint8_t _want = 0;
};

#endif
