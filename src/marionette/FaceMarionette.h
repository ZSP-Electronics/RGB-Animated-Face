#ifndef FACE_MARIONETTE_H
#define FACE_MARIONETTE_H

// Pulls the face's strings: moods in any mixture, or a whole FacePose from a model, turned
// into calls on the face every frame. The face still does all the easing and drawing.
//
//   #include <RGBRoboFace.h>
//   #include <interactions/Interactions.h>
//   #include <marionette/FaceMarionette.h>
//
//   RGBroboFace face;
//   Interactions<1> interactions(face);
//   FaceMarionette marionette;
//
//   void setup() {
//     face.begin(...);
//     face.addMouth(true);
//     FaceSize size;                  // the normal size, in pixels
//     size.eyeWidth = 80;
//     size.eyeHeight = 90;
//     interactions.add(marionette).setSize(size);
//   }
//   ...
//     marionette.setMood(Happy, 0.7f);    // mostly happy...
//     marionette.setMood(Tired, 0.3f);    // ...and a bit tired
//     marionette.lookAt(-0.5f, 0.2f);     // left, a little up
//
// setInputs() tells it what the robot senses: it looks at the person and opens its mouth with
// the robot's voice. With setModel(), a small network trained on your own examples also
// adjusts the face to the moods and the inputs together (FaceModel.h, tools/face-model).
//
// Whole poses can come from elsewhere too, about 30 a second: marionette.setPose(pose). A
// pose with a bad number in it is refused, and when no good pose has come for
// setPoseTimeout() the face goes back to the moods by itself.
//
// It sets the eyes' size, spacing and lids, the face's offset and the mouth every frame, so
// it must be the only thing that does. Add it last, and leave out interactions that set
// expressions (they are undone the same frame). Blinks, shakes and tears stay free to use, and
// so do colours unless useMoodColors() is on.
//
// RTOS: like any interaction's inputs, from a task other than the face's call these inside
// interactions.write([&] { marionette.setPose(pose); }).

#include "../interactions/InteractionBase.h"
#include "FacePose.h"
#include "FaceModel.h"

// The face at its normal size, in pixels: what a pose's 1.0 stands for.
struct FaceSize {
  int eyeWidth = 50, eyeHeight = 50, eyeRadius = 8, eyeSpacing = 5;
  int mouthWidth = 50, mouthHeight = 50;
  int gazeX = 15, gazeY = 15;  // how far the face moves when it looks fully to one side
};

class FaceMarionette : public InteractionBase {
public:
  FaceMarionette() {
    for (int e = 0; e < EMOTIONS_COUNT; e++) {
      _poses[e] = expressionPose((eEmotions)e);
      _colors[e] = expressionColor((eEmotions)e);
      _target[e] = _level[e] = 0;
    }
  }

  FaceMarionette &setSize(const FaceSize &size) {
    _size = size;
    return *this;
  }

  // Moods: how much of each, 0..1. They add up, and share the face when they come to more
  // than 1; what is left below 1 is Normal. Each eases to its new level over setMoodTime().
  FaceMarionette &setMood(eEmotions e, float amount) {
    if (known(e)) _target[e] = unit(amount);
    return *this;
  }
  // Only this mood, all others to 0.
  FaceMarionette &setOnlyMood(eEmotions e, float amount = 1) {
    clearMoods();
    return setMood(e, amount);
  }
  FaceMarionette &clearMoods() {
    for (float &t : _target) t = 0;
    return *this;
  }
  float mood(eEmotions e) const { return known(e) ? _level[e] : 0; }  // where it is now
  // Time for a mood to get about two thirds of the way to its new level (default 300 ms).
  FaceMarionette &setMoodTime(uint16_t ms) {
    _moodMs = ms;
    return *this;
  }
  // The pose a mood stands for, to change to taste.
  FacePose &moodPose(eEmotions e) { return _poses[known(e) ? e : Normal]; }

  // Colour the eyes and mouth by mood. Moods mix their colours the way they mix their poses,
  // and what is left below 1 is Normal's colour. It follows the moods during a setPose() too.
  // Off to start with; switched off again, the face keeps the colour it has.
  FaceMarionette &useMoodColors(bool on = true) {
    _colorsOn = on;
    return *this;
  }
  // The colour (RGB565) of a mood, Normal included.
  FaceMarionette &setMoodColor(eEmotions e, uint16_t color) {
    if (known(e)) _colors[e] = color;
    return *this;
  }
  uint16_t moodColor(eEmotions e) const { return _colors[known(e) ? e : Normal]; }
  // The moods' colours mixed, as they are now.
  uint16_t color() const {
    const float share = moodShare();
    float c[3];
    split(_colors[Normal], c);
    const float base[3] = {c[0], c[1], c[2]};
    for (int e = 0; e < EMOTIONS_COUNT; e++) {
      if (e == Normal || _level[e] <= 0) continue;
      float m[3];
      split(_colors[e], m);
      for (int i = 0; i < 3; i++) c[i] += _level[e] * share * (m[i] - base[i]);
    }
    return (uint16_t)((int)lroundf(c[0]) << 11 | (int)lroundf(c[1]) << 5 | (int)lroundf(c[2]));
  }

  // Where to look with moods, -1..1: right and up are positive. A setPose() pose has its own.
  FaceMarionette &lookAt(float x, float y) {
    _lookX = x > 0 ? unit(x) : -unit(-x);
    _lookY = y > 0 ? unit(y) : -unit(-y);
    return *this;
  }
  // The robot's own speech level, 0..1: opens the mouth at least this far, in any mood.
  FaceMarionette &setSpeech(float level) {
    _speech = unit(level);
    return *this;
  }

  // What the robot senses now. While a person is seen the face looks at them, on top of
  // lookAt(); speech does what setSpeech() does. A model gets all of it.
  FaceMarionette &setInputs(const FaceInputs &in) {
    _in = in;
    for (int i = 0; i < FaceInputs::COUNT; i++) {  // -1..1, NaN: 0
      const float v = in.get(i);
      _in.set(i, v > 0 ? unit(v) : -unit(-v));
    }
    return setSpeech(_in.speech);
  }
  // A trained model, used from the next frame; nullptr for the moods alone. It must live as
  // long as it is used. False, and not used, if its weights do not fit this library version.
  bool setModel(const FaceModel *model) {
    _net = model && model->ready() ? model : nullptr;
    return !model || _net;
  }
  // The pose the moods, and the person's place, give without the model.
  FacePose rules() const { return blend(); }

  // A whole face from outside. Values outside their range are clamped. False, and ignored, if
  // one is not a number.
  bool setPose(const FacePose &pose) {
    if (!pose.valid()) return false;
    _model = pose;
    _model.clamp();
    _posed = _fresh = true;
    return true;
  }
  // How long the last pose holds when no new one comes (default 500 ms).
  FaceMarionette &setPoseTimeout(uint16_t ms) {
    _timeout = ms;
    return *this;
  }
  void releasePose() { _posed = _fresh = false; }  // back to the moods now
  bool posed() const { return _posed; }            // a pose from setPose() is in charge

  // What the face was last told to do.
  const FacePose &pose() const { return _now_pose; }

protected:
  bool check() override { return true; }

  void perform() override {
    const unsigned long t = now();
    stepMoods(t);
    if (_fresh) {
      _fresh = false;
      _poseAt = t;
    } else if (_posed && t - _poseAt > _timeout) {
      _posed = false;
    }
    FacePose p = _posed ? _model : blend();
    if (!_posed && _net) _net->correct(_level, _in, p);  // a bad result leaves p as it was
    if (_speech > p.mouthOpen) p.mouthOpen = _speech;
    apply(p);
    if (_colorsOn) applyColor(color());
    _now_pose = p;
  }

private:
  static bool known(eEmotions e) { return (int)e >= 0 && (int)e < EMOTIONS_COUNT; }
  static float unit(float v) { return !(v > 0) ? 0 : v > 1 ? 1 : v; }  // NaN: 0
  static int px(int size, float scale) { return (int)lroundf(size * scale); }

  void stepMoods(unsigned long t) {
    const float dt = _started ? (float)(t - _last) : 0;
    _started = true;
    _last = t;
    const float k = _moodMs ? 1.0f - expf(-dt / _moodMs) : 1.0f;
    for (int e = 0; e < EMOTIONS_COUNT; e++) {
      _level[e] += (_target[e] - _level[e]) * k;
      if (fabsf(_target[e] - _level[e]) < 0.002f) _level[e] = _target[e];
    }
  }

  // What each level counts for: less when they add up to more than 1. Normal has a level too:
  // asked for next to other moods, it takes its share.
  float moodShare() const {
    float sum = 0;
    for (float l : _level) sum += l;
    return sum > 1 ? 1 / sum : 1;
  }

  static void split(uint16_t c, float *rgb) {
    rgb[0] = (float)(c >> 11);
    rgb[1] = (float)(c >> 5 & 0x3F);
    rgb[2] = (float)(c & 0x1F);
  }

  // At once: the moods ease already, and a fade restarted every frame would trail behind.
  void applyColor(uint16_t c) {
    RGBroboFace &f = face();
    const uint16_t fade = f.colorFadeTime();
    f.setColorFadeTime(0);
    f.setEyeColor(c);
    f.setMouthColor(c);
    f.setColorFadeTime(fade);
  }

  // Normal, moved toward each mood's pose by that mood's share.
  FacePose blend() const {
    const float share = moodShare();
    FacePose p = _poses[Normal];
    for (int e = 0; e < EMOTIONS_COUNT; e++) {
      if (e == Normal || _level[e] <= 0) continue;
      const float w = _level[e] * share;
      for (int i = 0; i < FacePose::COUNT; i++)
        p.set(i, p.get(i) + w * (_poses[e].get(i) - _poses[Normal].get(i)));
    }
    const float person = _in.personSeen > 0.5f ? 1 : 0;
    p.gazeX += _lookX + person * _in.personX;
    p.gazeY += _lookY + person * _in.personY;
    if (!p.valid()) p = FacePose();  // a moodPose() was given a bad number
    p.clamp();
    return p;
  }

  void apply(const FacePose &p) {
    RGBroboFace &f = face();
    if (f.expression() != Normal) f.setEyeExpression(Normal);  // or Surprised would hide the lids
    const EyePose &l = p.eye[LEFT], &r = p.eye[RIGHT];
    f.setEyeWidth(px(_size.eyeWidth, l.width), px(_size.eyeWidth, r.width));
    f.setEyeHeight(px(_size.eyeHeight, l.height), px(_size.eyeHeight, r.height));
    f.setEyeBorderradius(px(_size.eyeRadius, l.radius), px(_size.eyeRadius, r.radius));
    f.setEyeSpacebetween(px(_size.eyeSpacing, p.eyeSpacing));
    for (int s = LEFT; s <= RIGHT; s++) {  // after the size: the depths come from it
      const EyePose &e = p.eye[s];
      f.setEyelid(s, TOP, e.topOuter, e.topInner, e.topCover);
      f.setEyelid(s, BOTTOM, e.botOuter, e.botInner, e.botCover, e.botRound);
    }
    f.setFaceHorizontalOffset(px(_size.gazeX, p.gazeX));
    f.setFaceVerticalOffset(px(_size.gazeY, -p.gazeY));  // up is less y
    f.setMouthWidth(px(_size.mouthWidth, p.mouthWidth));
    f.setMouthHeight(px(_size.mouthHeight, p.mouthHeight));
    f.setMouthCurve(p.mouthCurve);
    f.setMouthOpen((uint8_t)lroundf(p.mouthOpen * 255));
    const bool blink = p.blink > 0.5f;
    if (blink && !_blinked) f.blinkEyes();
    _blinked = blink;
  }

  FaceSize _size;
  FacePose _poses[EMOTIONS_COUNT];
  uint16_t _colors[EMOTIONS_COUNT];
  bool _colorsOn = false;
  float _target[EMOTIONS_COUNT];
  float _level[EMOTIONS_COUNT];
  uint16_t _moodMs = 300;
  float _lookX = 0, _lookY = 0;
  float _speech = 0;

  FaceInputs _in;
  const FaceModel *_net = nullptr;

  FacePose _model;  // the last setPose()
  FacePose _now_pose;
  bool _posed = false;
  bool _fresh = false;  // a pose came since the last frame
  uint16_t _timeout = 500;
  unsigned long _poseAt = 0;

  bool _started = false;
  bool _blinked = false;
  unsigned long _last = 0;
};

#endif
