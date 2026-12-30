#ifndef FACE_MODEL_H
#define FACE_MODEL_H

// A small neural network that corrects the hand-made moods. FaceMarionette works out its
// usual mood blend, and the model adds a correction to each of the pose's numbers, learned
// from examples made in tools/face-model. With no model, or for anything it was never shown,
// the face is close to the mood blend.
//
//   #include <marionette/FaceMarionette.h>
//   #include "face_model.h"               // written by tools/face-model/train.py
//
//   marionette.setModel(&faceModel);
//   ...
//     FaceInputs in;                      // every loop: what the robot senses now
//     in.touched = touch.pressed;
//     marionette.setInputs(in);

#include "FacePose.h"

// What the robot senses, scaled to about -1..1 or 0..1. Leave out (0) what it does not have,
// and keep the same scales in the pose tool's examples and on the robot.
struct FaceInputs {
  float personX = 0, personY = 0;  // where the person's face is: -1..1, right and up positive
  float personSeen = 0;            // 1 while a person is in view
  float nearness = 0;              // 0 far or nothing .. 1 touching the sensor
  float touched = 0;               // 1 while the screen is touched
  float touchX = 0, touchY = 0;    // where: -1..1, right and up positive (0 when not touched)
  float touchRecent = 0;           // 1 at a touch, falling evenly to 0 over 5 s after it
  float shaking = 0;               // 0 still .. 1 shaken hard
  float turning = 0;               // -1..1: turn rate, 1 = 180 degrees a second to the right
  float roll = 0, pitch = 0;       // -1..1: 1 = 90 degrees, right side down / nose up
  float sound = 0;                 // 0 quiet .. 1 loud: the room, not the robot's own voice
  float speech = 0;                // 0..1: the robot's own voice
  float batteryLow = 0;            // 0 full .. 1 empty
  float lonely = 0;                // 0 just had attention .. 1 none for 5 minutes

  static constexpr int COUNT = 16;
  float get(int i) const {
    const float *const f[] = {&personX, &personY, &personSeen, &nearness, &touched, &touchX,
                              &touchY,  &touchRecent, &shaking, &turning, &roll, &pitch,
                              &sound,   &speech,  &batteryLow, &lonely};
    return *f[i];
  }
  void set(int i, float v) {
    float *const f[] = {&personX, &personY, &personSeen, &nearness, &touched, &touchX,
                        &touchY,  &touchRecent, &shaking, &turning, &roll, &pitch,
                        &sound,   &speech,  &batteryLow, &lonely};
    *f[i] = v;
  }
};

// Inputs: the level of every emotion after Normal, then the FaceInputs. Two hidden layers of
// `hidden` tanh units. Outputs: a correction for each FacePose number, in parts of its range.
// The weights are one list: for each layer, every unit's weights in turn, then the biases.
class FaceModel {
public:
  static constexpr int FORMAT = 1;  // raised when the inputs, outputs or layout change
  static constexpr int MOODS = EMOTIONS_COUNT - 1;
  static constexpr int INPUTS = MOODS + FaceInputs::COUNT;
  static constexpr int OUTPUTS = FacePose::COUNT;
  static constexpr int MAX_HIDDEN = 64;

  static constexpr long weightCount(int hidden) {
    return (long)hidden * (INPUTS + 1) + (long)hidden * (hidden + 1) + (long)OUTPUTS * (hidden + 1);
  }

  // The weights are not copied: they must outlive the model (a const array in flash).
  FaceModel(const float *weights, long count, int hidden)
    : _w(weights), _hidden(hidden),
      _ready(weights && hidden > 0 && hidden <= MAX_HIDDEN && count == weightCount(hidden)) {}

  bool ready() const { return _ready; }  // false: the weights do not fit this version

  // levels[e] is the level of emotion e, Normal included (it is skipped). Adds the correction
  // to pose. False, with pose untouched, when the model is not ready or gives a bad number.
  bool correct(const float *levels, const FaceInputs &in, FacePose &pose) const {
    if (!_ready) return false;
    float x[INPUTS], a[MAX_HIDDEN], b[MAX_HIDDEN], y[OUTPUTS];
    for (int i = 0; i < MOODS; i++) x[i] = levels[i + 1];
    for (int i = 0; i < FaceInputs::COUNT; i++) x[MOODS + i] = in.get(i);
    const float *w = layer(_w, x, INPUTS, a, _hidden, true);
    w = layer(w, a, _hidden, b, _hidden, true);
    layer(w, b, _hidden, y, OUTPUTS, false);
    FacePose p = pose;
    for (int i = 0; i < BLINK; i++) {  // blinks are not learned
      float lo, hi;
      FacePose::range(i, lo, hi);
      p.set(i, p.get(i) + y[i] * (hi - lo));
    }
    if (!p.valid()) return false;
    p.clamp();
    pose = p;
    return true;
  }

private:
  static constexpr int BLINK = FacePose::COUNT - 1;

  static const float *layer(const float *w, const float *x, int nx, float *y, int ny, bool squash) {
    const float *bias = w + (long)nx * ny;
    for (int j = 0; j < ny; j++) {
      float s = bias[j];
      for (int i = 0; i < nx; i++) s += w[i] * x[i];
      w += nx;
      y[j] = squash ? tanhf(s) : s;
    }
    return bias + ny;
  }

  const float *_w;
  int _hidden;
  bool _ready;
};

#endif
