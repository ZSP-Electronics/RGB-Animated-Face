#ifndef FACE_POSE_H
#define FACE_POSE_H

// A whole face as 28 numbers, independent of its size in pixels: what a controller (a mood
// blend, a small neural network) puts out and FaceMarionette.h applies to the face.

#include <math.h>
#include <stdint.h>
#include "../RGBRoboFace.h"

// One eye. Outer and inner are its corners: inner is the side toward the other eye, so the
// same numbers on both eyes make a symmetrical face. Lid depths are 0..1 of the open height.
struct EyePose {
  float width = 1, height = 1, radius = 1;           // times the face's normal size
  float topOuter = 0, topInner = 0, topCover = 0;    // upper lid: see setEyelid()
  float botOuter = 0, botInner = 0, botCover = 0;    // lower lid
  float botRound = 0;                                // rounds botCover, times the corner radius
};

struct FacePose {
  static constexpr int COUNT = 28;

  EyePose eye[2];                       // LEFT, RIGHT
  float gazeX = 0, gazeY = 0;           // -1..1: right and up are positive
  float eyeSpacing = 1;                 // times normal
  float mouthCurve = 0.2f;              // -1 frown .. 1 smile
  float mouthOpen = 0;                  // 0..1
  float mouthWidth = 1, mouthHeight = 1;  // times normal
  float blink = 0;                      // rising past 0.5 blinks once

  // The same numbers as a list, in the order above: a model's output layer. i is 0..COUNT-1.
  float get(int i) const { return *at(const_cast<FacePose &>(*this), i); }
  void set(int i, float v) { *at(*this, i) = v; }

  // The range value i is kept in.
  static void range(int i, float &lo, float &hi) {
    static const float EYE[10][2] = {{0.3f, 1.6f}, {0.05f, 1.6f}, {0, 2}, {0, 1}, {0, 1},
                                     {0, 1},       {0, 1},        {0, 1}, {0, 1}, {0, 4}};
    static const float REST[8][2] = {{-1, 1}, {-1, 1}, {0, 3}, {-1, 1}, {0, 1}, {0.3f, 1.6f}, {0.3f, 2}, {0, 1}};
    const float *r = i < 20 ? EYE[i % 10] : REST[i - 20];
    lo = r[0];
    hi = r[1];
  }

  // Every value is a real number (no NaN or infinity).
  bool valid() const {
    for (int i = 0; i < COUNT; i++)
      if (!(fabsf(get(i)) <= 1e6f)) return false;
    return true;
  }
  // Pulls every value into its range. Call valid() first.
  void clamp() {
    for (int i = 0; i < COUNT; i++) {
      float lo, hi;
      range(i, lo, hi);
      const float v = get(i);
      set(i, v < lo ? lo : v > hi ? hi : v);
    }
  }

private:
  static float *at(FacePose &p, int i) {
    if (i < 20) {
      EyePose &e = p.eye[i / 10];
      float *const f[] = {&e.width,    &e.height,   &e.radius,   &e.topOuter, &e.topInner,
                          &e.topCover, &e.botOuter, &e.botInner, &e.botCover, &e.botRound};
      return f[i % 10];
    }
    float *const f[] = {&p.gazeX,     &p.gazeY,      &p.eyeSpacing,  &p.mouthCurve,
                        &p.mouthOpen, &p.mouthWidth, &p.mouthHeight, &p.blink};
    return f[i - 20];
  }
};

// The pose for each expression, set by hand. The eyes are the ones setEyeExpression() makes
// (Surprised with its own, taller proportions); the mouths use the full range of the curve.
inline FacePose expressionPose(eEmotions emotion) {
  FacePose p;
  EyePose &l = p.eye[LEFT], &r = p.eye[RIGHT];
  switch (emotion) {
    case Happy:
      l.botCover = r.botCover = 1 / 3.0f;
      p.mouthCurve = 0.7f;
      break;
    case Excited:
      l.botCover = r.botCover = 0.5f;
      l.botRound = r.botRound = 2;
      p.mouthCurve = 1;
      p.mouthOpen = 0.5f;
      break;
    case Surprised:
      l.height = r.height = 1.4f;
      p.mouthCurve = 0;
      p.mouthOpen = 0.9f;
      p.mouthWidth = 0.7f;
      break;
    case Focused:
      l.topCover = r.topCover = 1 / 3.0f;
      l.botCover = r.botCover = 0.5f;
      p.mouthCurve = 0;
      break;
    case Annoyed:
      l.topCover = r.topCover = 0.5f;
      r.botCover = 1 / 3.0f;
      p.mouthCurve = -0.3f;
      break;
    case Skeptic:
      r.topInner = 0.5f;
      p.mouthCurve = -0.1f;
      break;
    case Angry:
      l.topInner = r.topInner = 0.5f;
      p.mouthCurve = -0.6f;
      break;
    case Furious:
      l.topInner = r.topInner = 0.5f;
      l.botCover = r.botCover = 1 / 3.0f;
      p.mouthCurve = -1;
      p.mouthOpen = 0.3f;
      break;
    case Disgust:
      l.topInner = 1 / 3.0f;
      l.botCover = 0.5f;
      r.topOuter = 0.5f;
      r.botInner = 0.5f;
      p.mouthCurve = -0.7f;
      break;
    case Sad:
      l.topOuter = r.topOuter = 0.5f;
      p.mouthCurve = -0.8f;
      break;
    case Worried:
      l.topOuter = r.topOuter = 1 / 3.0f;
      l.botCover = r.botCover = 0.2f;
      l.botRound = r.botRound = 0.5f;
      p.mouthCurve = -0.4f;
      break;
    case Confused:
      l.topCover = 1 / 3.0f;
      l.botCover = 0.25f;
      r.topOuter = 0.25f;
      p.mouthCurve = -0.15f;
      break;
    case Tired:
      l.topOuter = r.topOuter = 0.5f;
      l.botCover = r.botCover = 0.5f;
      p.mouthCurve = -0.1f;
      break;
    case Sleep:
      l.topCover = r.topCover = l.botCover = r.botCover = 0.49f;
      p.mouthCurve = 0.1f;
      break;
    default:  // Normal
      break;
  }
  return p;
}

// The colour for each expression (RGB565), all bright enough to read on black.
inline uint16_t expressionColor(eEmotions emotion) {
  switch (emotion) {
    case Happy: return RGB565(255, 216, 61);      // yellow
    case Excited: return RGB565(255, 154, 31);    // orange
    case Surprised: return RGB565(127, 233, 255); // pale cyan
    case Focused: return RGB565(64, 200, 224);    // teal
    case Annoyed: return RGB565(255, 138, 92);    // coral
    case Skeptic: return RGB565(201, 184, 255);   // lavender
    case Angry: return RGB565(255, 59, 48);       // red
    case Furious: return RGB565(255, 0, 0);       // pure red
    case Disgust: return RGB565(123, 214, 75);    // green
    case Sad: return RGB565(77, 141, 255);        // blue
    case Worried: return RGB565(169, 180, 194);   // grey
    case Confused: return RGB565(213, 155, 255);  // violet
    case Tired: return RGB565(143, 163, 217);     // dull blue
    case Sleep: return RGB565(85, 102, 170);      // dark blue
    default: return RGB565(255, 255, 255);        // Normal: white
  }
}

#endif
