#include "RGBRoboFace.h"

RGBroboFace::RGBroboFace(int width, int height)
  : Animated_Face(width, height) {}
RGBroboFace::RGBroboFace()
  : Animated_Face() {}

// begin(TFT_eSprite*) and update() are inline in RGBRoboFace.h (see the note there).

void RGBroboFace::GoTo_Normal() {
  set_eye_lid_position(LEFT, TOP, 0, 0, 0, 0, 0, 0);
  set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, 0, 0);
  set_eye_lid_position(RIGHT, TOP, 0, 0, 0, 0, 0, 0);
  set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, 0, 0);
}

void RGBroboFace::setEyeExpression(eEmotions emotion) {
  if ((int)emotion != _lastEmotion) {
    _lastEmotion = (int)emotion;
  }
  if (emotion != Surprised) {
    setSurpriseEmotion(false);
    GoTo_Normal();
  }

  // The mouth that goes with each expression (only drawn with addMouth).
  switch (emotion) {
    case Happy:
    case Excited:
      setMouthShape(MouthShape::Smile);
      break;
    case Surprised:
      setMouthShape(MouthShape::Surprised);
      break;
    case Annoyed:
    case Angry:
    case Furious:
    case Disgust:
    case Sad:
    case Worried:
      setMouthShape(MouthShape::Frown);
      break;
    default:  // Normal, Focused, Skeptic, Confused, Tired, Sleep
      setMouthShape(MouthShape::Neutral);
      break;
  }

  // The eyes' open size, so the lids come out right even when set in the middle of a blink.
  const int hL = openEyeHeight(LEFT), hR = openEyeHeight(RIGHT);
  const int rL = openEyeRadius(LEFT), rR = openEyeRadius(RIGHT);

  switch (emotion) {
    //set_eye_lid_position(eye, side, y1, y2, x3, y3, height, radius)
    //Slants use y1 (the eye's left side) and y2 (its right) only: see struct eyelid.
    case Normal:
      set_eye_lid_position(LEFT, TOP, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, TOP, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, 0, 0);
      break;
    case Angry:
      set_eye_lid_position(LEFT, TOP, 0, hL / 2, 0, 0, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, TOP, hR / 2, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, 0, 0);
      break;
    case Disgust:
      set_eye_lid_position(LEFT, TOP, 0, hL / 3, 0, 0, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, hL / 2, 0);
      set_eye_lid_position(RIGHT, TOP, 0, hR / 2, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, hR / 2, 0, 0, 0, 0, 0);  // slant up from the bottom edge
      break;
    case Happy:
      set_eye_lid_position(LEFT, TOP, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, hL / 3, 0);
      set_eye_lid_position(RIGHT, TOP, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, hR / 3, 0);
      break;
    case Excited:
      set_eye_lid_position(LEFT, TOP, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, hL / 2, rL * 2);
      set_eye_lid_position(RIGHT, TOP, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, hR / 2, rR * 2);
      break;
    case Sad:
      set_eye_lid_position(LEFT, TOP, hL / 2, 0, 0, 0, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, TOP, 0, hR / 2, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, 0, 0);
      break;
    case Worried:  // a smaller droop than Sad, with tense (raised, rounded) lower lids
      set_eye_lid_position(LEFT, TOP, hL / 3, 0, 0, 0, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, hL / 5, hL / 8);
      set_eye_lid_position(RIGHT, TOP, 0, hR / 3, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, hR / 5, hR / 8);
      break;
    case Confused:  // lopsided: the left eye squints, the right is wide with a tilted lid
      set_eye_lid_position(LEFT, TOP, 0, 0, 0, 0, hL / 3, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, hL / 4, 0);
      set_eye_lid_position(RIGHT, TOP, 0, hR / 4, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, 0, 0);
      break;
    case Focused:
      set_eye_lid_position(LEFT, TOP, 0, 0, 0, 0, hL / 3, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, hL / 2, 0);
      set_eye_lid_position(RIGHT, TOP, 0, 0, 0, 0, hL / 3, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, hR / 2, 0);
      break;
    case Annoyed:
      set_eye_lid_position(LEFT, TOP, 0, 0, 0, 0, hL / 2, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, TOP, 0, 0, 0, 0, hL / 2, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, hL / 3, 0);
      break;
    case Surprised:
      setSurpriseEmotion(true);
      break;
    case Skeptic:
      set_eye_lid_position(LEFT, TOP, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, TOP, hR / 2, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, 0, 0);
      break;
    // case Frustrated:
    //   break;
    // case Unimpressed:
    //   break;
    case Tired:
      set_eye_lid_position(LEFT, TOP, hR / 2, 0, 0, 0, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, hR / 2, 0);
      set_eye_lid_position(RIGHT, TOP, 0, hR / 2, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, hR / 2, 0);
      break;
    case Sleep:
      set_eye_lid_position(LEFT, TOP, 0, 0, 0, 0, (hL / 2) - 1, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, (hL / 2) - 1, 0);
      set_eye_lid_position(RIGHT, TOP, 0, 0, 0, 0, (hR / 2) - 1, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, (hR / 2) - 1, 0);
      break;
    // case Suspicious:
    //   break;
    // case Squint:
    //   break;
    case Furious:
      set_eye_lid_position(LEFT, TOP, 0, hL / 2, 0, 0, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, hR / 3, 0);
      set_eye_lid_position(RIGHT, TOP, hR / 2, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, hR / 3, 0);
      break;
    // case Scared:
    //   break;
    default:
      set_eye_lid_position(LEFT, TOP, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, TOP, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, 0, 0);
      break;
  }
}
