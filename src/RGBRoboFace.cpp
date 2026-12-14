#include "RGBRoboFace.h"

RGBroboFace::RGBroboFace(int width, int height)
  : Animated_Face(width, height) {}
RGBroboFace::RGBroboFace()
  : Animated_Face() {}

#if ROBOFACE_TFT_ESPI
void RGBroboFace::begin(TFT_eSprite *sprite, bool dbug) {
  _sprite = sprite;
  _spriteDrawn = false;
  // TFT_eSPI keeps 16-bit sprites in the byte order its displays want, which is not
  // necessarily the CPU's. Draw a known colour through the sprite and look.
  uint16_t *px = sprite ? (uint16_t *)sprite->getPointer() : nullptr;
  if (px) {
    const uint16_t keep = px[0];
    sprite->drawPixel(0, 0, 0x1234);
    _spriteSwap = px[0] == 0x3412;
    px[0] = keep;
  }
  Animated_Face::begin(sprite ? sprite->width() : 0, sprite ? sprite->height() : 0, dbug);
}

void RGBroboFace::update() {
  uint16_t *px = _sprite ? (uint16_t *)_sprite->getPointer() : nullptr;
  if (!px) return; // no sprite, or createSprite() failed
  tick();
  zgfx::Rect dirty[MAX_DIRTY];
  if (!takeDirty(dirty) && _spriteDrawn) return; // nothing moved: the sprite is still right
  const int w = _sprite->width(), h = _sprite->height();
  zgfx::Canvas c(px, w, h);
  render(c, 0, 0); // clears to the background first, so the old frame does not matter
  if (_spriteSwap)
    for (int i = 0; i < w * h; i++) px[i] = (uint16_t)((px[i] >> 8) | (px[i] << 8));
  _spriteDrawn = true;
}
#endif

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

  switch (emotion) {
    //set_eye_lid_position(eye, side, y1, y2, x3, y3, height, radius)
    case Normal:
      set_eye_lid_position(LEFT, TOP, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, TOP, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, 0, 0);
      break;
    case Angry:
      set_eye_lid_position(LEFT, TOP, 0, 0, _eyes[LEFT].width, _eyes[LEFT].height / 2, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, TOP, 0, 0, 0, _eyes[RIGHT].height / 2, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, 0, 0);
      break;
    case Disgust:
      set_eye_lid_position(LEFT, TOP, 0, 0, _eyes[LEFT].width, _eyes[LEFT].height / 3, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, _eyes[LEFT].height / 2, 0);
      set_eye_lid_position(RIGHT, TOP, 0, 0, _eyes[RIGHT].width, _eyes[RIGHT].height / 2, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, _eyes[RIGHT].height, _eyes[RIGHT].height, 0, _eyes[RIGHT].height / 2, 0, 0);
      break;
    case Happy:
      set_eye_lid_position(LEFT, TOP, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, _eyes[LEFT].height / 3, 0);
      set_eye_lid_position(RIGHT, TOP, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, _eyes[RIGHT].height / 3, 0);
      break;
    case Excited:
      set_eye_lid_position(LEFT, TOP, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, _eyes[LEFT].height / 2, _eyes[LEFT].radius * 2);
      set_eye_lid_position(RIGHT, TOP, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, _eyes[RIGHT].height / 2, _eyes[RIGHT].radius * 2);
      break;
    case Sad:
      set_eye_lid_position(LEFT, TOP, 0, 0, 0, _eyes[LEFT].height / 2, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, TOP, 0, 0, _eyes[RIGHT].width, _eyes[RIGHT].height / 2, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, 0, 0);
      break;
    // case Worried:
    //   break;
    case Focused:
      set_eye_lid_position(LEFT, TOP, 0, 0, 0, 0, _eyes[LEFT].height / 3, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, _eyes[LEFT].height / 2, 0);
      set_eye_lid_position(RIGHT, TOP, 0, 0, 0, 0, _eyes[LEFT].height / 3, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, _eyes[RIGHT].height / 2, 0);
      break;
    case Annoyed:
      set_eye_lid_position(LEFT, TOP, 0, 0, 0, 0, _eyes[LEFT].height / 2, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, TOP, 0, 0, 0, 0, _eyes[LEFT].height / 2, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, _eyes[LEFT].height / 3, 0);
      break;
    case Surprised:
      setSurpriseEmotion(true);
      break;
    case Skeptic:
      set_eye_lid_position(LEFT, TOP, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, 0, 0);
      set_eye_lid_position(RIGHT, TOP, 0, 0, 0, _eyes[RIGHT].height / 2, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, 0, 0);
      break;
    // case Frustrated:
    //   break;
    // case Unimpressed:
    //   break;
    case Tired:
      set_eye_lid_position(LEFT, TOP, 0, 0, 0, _eyes[RIGHT].height / 2, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, _eyes[RIGHT].height / 2, 0);
      set_eye_lid_position(RIGHT, TOP, 0, 0, _eyes[RIGHT].width, _eyes[RIGHT].height / 2, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, _eyes[RIGHT].height / 2, 0);
      break;
    case Sleep:
      set_eye_lid_position(LEFT, TOP, 0, 0, 0, 0, (_eyes[LEFT].height / 2) - 1, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, (_eyes[LEFT].height / 2) - 1, 0);
      set_eye_lid_position(RIGHT, TOP, 0, 0, 0, 0, (_eyes[RIGHT].height / 2) - 1, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, (_eyes[RIGHT].height / 2) - 1, 0);
      break;
    // case Suspicious:
    //   break;
    // case Squint:
    //   break;
    case Furious:
      set_eye_lid_position(LEFT, TOP, 0, 0, _eyes[LEFT].width, _eyes[LEFT].height / 2, 0, 0);
      set_eye_lid_position(LEFT, BOTTOM, 0, 0, 0, 0, _eyes[RIGHT].height / 3, 0);
      set_eye_lid_position(RIGHT, TOP, 0, 0, 0, _eyes[RIGHT].height / 2, 0, 0);
      set_eye_lid_position(RIGHT, BOTTOM, 0, 0, 0, 0, _eyes[RIGHT].height / 3, 0);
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
