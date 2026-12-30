#include "Animated_Face.h"

Animated_Face::Animated_Face(int width, int height) {
  _screenWidth = _prevScreenWidth = width;
  _screenHeight = _prevScreenHeight = height;
}

Animated_Face::Animated_Face() {}


//*********************************************************************************************
//  GENERAL METHODS
//*********************************************************************************************

void Animated_Face::begin(int width, int height, bool dbug) {
  _debug = dbug;
  _screenWidth = _prevScreenWidth = width;
  _screenHeight = _prevScreenHeight = height;
  _snapValid = false;
  init();
}

bool Animated_Face::tick() {
  if (millis() - fpsTimer < (unsigned long)_frameInterval)
    return false;
  if (_frameHook)
    _frameHook->onFrame(millis());  // the interactions: their changes show this frame
  stepFace();
  fpsTimer = millis();
  setup_complete = true;
  return true;
}

void Animated_Face::init() {
  for (int i = 0; i < FADE_COUNT; i++)
    _fade[i].active = false;  // the colours are reset below
  _shakeMs = 0;
  _tears = false;

  // BUILD DEFAULT FACE
  // DEFAULT Position
  _faceCenter_x = _faceCenter_xNext = _screenWidth / 2;
  _faceCenter_y = _faceCenter_yNext = _screenHeight / 2;

  // BUILD EYE USING DEFAULTS
  // Start eyes as closed
  for (uint8_t i = 0; i < 6; i++) {
    _eyes[i].width = eyeWidthDefault;
    _eyes[i].height = eyeHeightDefault;
    _eyes[i].heightOffset = eyeHeightOffsetDefault;
    _eyes[i].radius = eyeBorderRadiusDefault;
    _eyes[i].distanceCenterX = spaceBetweenDefault;
    if (mouthActive) _eyes[i].distanceCenterY = spaceHeightDefault;
    else _eyes[i].distanceCenterY = 0;
    _eyes[i].color = _eyes[i].color2 = _eyeColorDefault;
    _eyes[i].gradient = FaceGradient::Solid;
    _eyes[i].open = false;
    _eyes[i].blinking = false;

    for (uint8_t j = 0; j < 2; j++) {
      _eyes[i].lids[j].y1 = 0;
      _eyes[i].lids[j].y2 = 0;
      _eyes[i].lids[j].x3 = 0;
      _eyes[i].lids[j].y3 = 0;
      _eyes[i].lids[j].height = 0;
      _eyes[i].lids[j].radius = 0;
    }
  }

  // EYE - Coordinates
  // Left
  _eyes[LEFT].cX = _faceCenter_x - (eyeWidthDefault + spaceBetweenDefault);
  _eyes[LEFT].cY = _faceCenter_y;

  // Right
  _eyes[RIGHT].cX = _faceCenter_x + spaceBetweenDefault + 1;
  _eyes[RIGHT].cY = _faceCenter_y;

  // SET Eyes to open
  open();

  //Mouth Init
  mouthLx = mouthLx_Next = _faceCenter_x;
  mouthLy = _faceCenter_y;
  mouthLy_Next = _faceCenter_y + mouthPaddingDefault;

  mouthWidth = mouthWidthNext = mouthWidthDefault;
  mouthHeight = mouthHeightNext = mouthHeightDefault;
  mouthRadius = mouthRadiusNext = mouthRadiusDefault;
  mouthPadding = mouthPaddingNext = mouthPaddingDefault;
}

void Animated_Face::close(bool left, bool right) {
  if (left) {
    _eyes[LEFT_NEXT].height = 1;  // blinking left eye
    _eyes[LEFT].open = false;     // left eye not opened (=closed)
    _eyes[LEFT].blinking = true;
  }
  if (right) {
    _eyes[RIGHT_NEXT].height = 1;  // blinking right eye
    _eyes[RIGHT].open = false;     // right eye not opened (=closed)
    _eyes[RIGHT].blinking = true;
  }
}

// Open eye(s)
void Animated_Face::open(bool left, bool right) {
  if (left) {
    _eyes[LEFT].open = true;  // left eye opened - if true, drawEyes() will take care of opening eyes again
    _eyes[LEFT].blinking = true;
  }
  if (right) {
    _eyes[RIGHT].open = true;  // right eye opened
    _eyes[RIGHT].blinking = true;
  }
}

// Trigger eyeblink(s) animation
void Animated_Face::blink(bool left, bool right) {
  close(left, right);
  open(left, right);
}

void Animated_Face::shake(uint16_t durationMs, uint8_t amplitude, uint16_t periodMs) {
  _shakeStart = millis();
  _shakeMs = durationMs;
  _shakeAmp = amplitude;
  _shakePeriod = periodMs ? periodMs : 1;
}

// This step's sideways offset: a sine swing that shrinks to nothing over the shake.
int Animated_Face::shakeOffset(unsigned long now) {
  if (!_shakeMs)
    return 0;
  const unsigned long t = now - _shakeStart;
  if (t >= _shakeMs) {
    _shakeMs = 0;
    return 0;
  }
  const float fade = 1.0f - (float)t / _shakeMs;
  return (int)lroundf(_shakeAmp * fade * sinf(6.2831853f * (float)t / _shakePeriod));
}

void Animated_Face::setTears(bool on) {
  if (on && !_tears) {
    _tearStart = millis();
    _tearPhase = 0;
  }
  _tears = on;
}

FaceRect Animated_Face::tearColumn(int side) const {
  const FaceRect b = eyeBounds(side);
  if (b.empty())
    return b;
  const int w = b.w / 6 > 3 ? b.w / 6 : 3;
  const int h = w + w / 2;
  const int fall = b.h * 2 / 3 > h * 2 ? b.h * 2 / 3 : h * 2;
  return FaceRect{(int16_t)(b.x + b.w / 2 - w / 2), (int16_t)(b.y + b.h + 2), (int16_t)w, (int16_t)(fall + h)};
}

FaceRect Animated_Face::tearDrop(int side, int k) const {
  FaceRect col = tearColumn(side);
  if (col.empty())
    return col;
  float p = _tearPhase + 0.5f * k;
  if (p >= 1.0f)
    p -= 1.0f;
  const int h = col.w + col.w / 2;
  col.y += (int16_t)(p * (col.h - h));
  col.h = h;
  return col;
}

void Animated_Face::renderTears(FaceCanvas &c, int ox, int oy) {
  if (!_tears)
    return;
  for (int side = LEFT; side <= RIGHT; side++) {
    if (!hasEye(side))
      continue;
    for (int k = 0; k < 2; k++) {
      const FaceRect d = tearDrop(side, k);
      roundRect(c, ox + d.x, oy + d.y, d.w, d.h, d.w / 2, _tearColor);
    }
  }
}

void Animated_Face::setFaceHorizontalOffset(int16_t offset) {
  _horizontal_padding = offset;
}
void Animated_Face::setFaceVerticalOffset(int16_t offset) {
  _vertical_padding = offset;
}

//*********************************************************************************************
//  SETTERS METHODS
//*********************************************************************************************
// Set automated eye blinking, minimal blink interval in full seconds and blink interval variation range in full seconds
void Animated_Face::setAutoblinker(bool active, int interval, int variation) {
  autoblinker = active;
  blinkInterval = interval;
  blinkIntervalVariation = variation;
}
void Animated_Face::setAutoblinker(bool active) {
  autoblinker = active;
}

void Animated_Face::resetTimers() {
  const unsigned long now = millis();
  blinktimer = now + (blinkInterval * 1000) + (random(blinkIntervalVariation) * 1000);
  idleAnimationTimer = now + (idleInterval * 1000) + (random(idleIntervalVariation) * 1000);
}

void Animated_Face::setEyeWidth(int both) {
  _eyes[LEFT_NEXT].width = both;
  _eyes[RIGHT_NEXT].width = both;
  _eyes[LEFT_DEFAULT].width = both;
  _eyes[RIGHT_DEFAULT].width = both;

  if (!setup_complete) {
    _eyes[LEFT].width = both;
    _eyes[RIGHT].width = both;
  }
}


void Animated_Face::setEyeWidth(int leftEye, int rightEye) {
  _eyes[LEFT_NEXT].width = leftEye;
  _eyes[RIGHT_NEXT].width = rightEye;
  _eyes[LEFT_DEFAULT].width = leftEye;
  _eyes[RIGHT_DEFAULT].width = rightEye;

  if (!setup_complete) {
    _eyes[LEFT].width = leftEye;
    _eyes[RIGHT].width = rightEye;
  }
  //eyeRwidthDefault = rightEye;

  //eyeLxNext = center_x - (eyeLwidthDefault + spaceBetweenDefault);
  //eyeRxNext = center_x + spaceBetweenDefault+2;
}

void Animated_Face::setEyeHeight(int both) {
  setEyeHeight(both, both);
}

void Animated_Face::setEyeHeight(int leftEye, int rightEye) {
  // A shut or closing eye stays that way; it reopens to the new height.
  if (!eyeClosing(LEFT)) _eyes[LEFT_NEXT].height = leftEye;
  if (!eyeClosing(RIGHT)) _eyes[RIGHT_NEXT].height = rightEye;
  _eyes[LEFT_DEFAULT].height = leftEye;
  _eyes[RIGHT_DEFAULT].height = rightEye;

  if (!setup_complete) {
    _eyes[LEFT].height = leftEye;
    _eyes[RIGHT].height = rightEye;
  }
  //eyeRheightDefault = rightEye;

  //eyeLyNext = center_y - (eyeLheightDefault/2);
  //eyeRyNext = center_y - (eyeRheightDefault/2);
}

void Animated_Face::setEyeHeightOffset(int leftEye, int rightEye) {
  _eyes[LEFT_NEXT].heightOffset = leftEye;
  _eyes[RIGHT_NEXT].heightOffset = rightEye;
  _eyes[LEFT_DEFAULT].heightOffset = leftEye;
  _eyes[RIGHT_DEFAULT].heightOffset = rightEye;

  if (!setup_complete) {
    _eyes[LEFT].heightOffset = leftEye;
    _eyes[RIGHT].heightOffset = rightEye;
  }
}

void Animated_Face::setEyeBorderradius(int both) {
  _eyes[LEFT_NEXT].radius = both;
  _eyes[RIGHT_NEXT].radius = both;
  _eyes[LEFT_DEFAULT].radius = both;
  _eyes[RIGHT_DEFAULT].radius = both;

  if (!setup_complete) {
    _eyes[LEFT].radius = both;
    _eyes[RIGHT].radius = both;
  }
}

// Set border radius for left and right eye
void Animated_Face::setEyeBorderradius(int leftEye, int rightEye) {
  _eyes[LEFT_NEXT].radius = leftEye;
  _eyes[RIGHT_NEXT].radius = rightEye;
  _eyes[LEFT_DEFAULT].radius = leftEye;
  _eyes[RIGHT_DEFAULT].radius = rightEye;

  if (!setup_complete) {
    _eyes[LEFT].radius = leftEye;
    _eyes[RIGHT].radius = rightEye;
  }
  //eyeRborderRadiusDefault = rightEye;
}

// Set space between the eyes, can also be negative
void Animated_Face::setEyeSpacebetween(int space) {
  _eyes[LEFT_NEXT].distanceCenterX = space;
  _eyes[RIGHT_NEXT].distanceCenterX = space;
  _eyes[LEFT_DEFAULT].distanceCenterX = space;
  _eyes[RIGHT_DEFAULT].distanceCenterX = space;

  if (!setup_complete) {
    _eyes[LEFT].distanceCenterX = space;
    _eyes[RIGHT].distanceCenterX = space;
  }
}

void Animated_Face::setEyeSpacebetween(int leftEye, int rightEye) {
  _eyes[LEFT_NEXT].distanceCenterX = leftEye;
  _eyes[RIGHT_NEXT].distanceCenterX = rightEye;
  _eyes[LEFT_DEFAULT].distanceCenterX = leftEye;
  _eyes[RIGHT_DEFAULT].distanceCenterX = rightEye;

  if (!setup_complete) {
    _eyes[LEFT].distanceCenterX = leftEye;
    _eyes[RIGHT].distanceCenterX = rightEye;
  }
}

void Animated_Face::setEyeColor(uint16_t color) {
  setEyeColor(color, color);
}

// A solid colour fades both gradient colours to it, so a gradient eye blends into a solid one.
void Animated_Face::setEyeColor(uint16_t l_color, uint16_t r_color) {
  fadeEye(LEFT, FaceGradient::solid(l_color));
  fadeEye(RIGHT, FaceGradient::solid(r_color));
}

void Animated_Face::setEyeColor(const FaceGradient &g) {
  setEyeColor(g, g);
}

void Animated_Face::setEyeColor(const FaceGradient &left, const FaceGradient &right) {
  fadeEye(LEFT, left);
  fadeEye(RIGHT, right);
}

// The direction switches at once (when there is one: a solid colour keeps the current one,
// so the gradient fades out evenly); the colours fade.
void Animated_Face::fadeEye(int side, const FaceGradient &g) {
  const bool solid = g.kind == FaceGradient::Solid;
  if (!solid) _eyes[side].gradient = g.kind;
  fadeColor(side == LEFT ? FADE_EYE_L : FADE_EYE_R, g.c0);
  fadeColor(side == LEFT ? FADE_EYE_L2 : FADE_EYE_R2, solid ? g.c0 : g.c1);
}

FaceGradient Animated_Face::eyeColor(int side) const {
  const eyes &e = _eyes[side == RIGHT ? RIGHT : LEFT];
  if (e.gradient == FaceGradient::Solid || e.color == e.color2) return FaceGradient::solid(e.color);
  return FaceGradient{(FaceGradient::Kind)e.gradient, e.color, e.color2};
}

void Animated_Face::setBGColor(uint16_t color) {
  fadeColor(FADE_BG, color);
}

void Animated_Face::setMouthColor(uint16_t color) {
  fadeColor(FADE_MOUTH, color);
}

//*********************************************************************************************
//  COLOUR FADES
//*********************************************************************************************
uint16_t Animated_Face::get_color_gradient(uint16_t from, uint16_t to, float t) {
  if (t <= 0.0f) return from;
  if (t >= 1.0f) return to;
  const int r = (int)lroundf(lerp((float)((from >> 11) & 0x1F), (float)((to >> 11) & 0x1F), t));
  const int g = (int)lroundf(lerp((float)((from >> 5) & 0x3F), (float)((to >> 5) & 0x3F), t));
  const int b = (int)lroundf(lerp((float)(from & 0x1F), (float)(to & 0x1F), t));
  return (uint16_t)((r << 11) | (g << 5) | b);
}

uint16_t &Animated_Face::fadeColorRef(int which) {
  switch (which) {
    case FADE_EYE_L: return _eyes[LEFT].color;
    case FADE_EYE_R: return _eyes[RIGHT].color;
    case FADE_EYE_L2: return _eyes[LEFT].color2;
    case FADE_EYE_R2: return _eyes[RIGHT].color2;
    case FADE_MOUTH: return _mouthColor;
    default: return _bgColor;
  }
}

// Start fading one colour toward `to`, from wherever it is now (mid-fade included).
void Animated_Face::fadeColor(int which, uint16_t to) {
  uint16_t &c = fadeColorRef(which);
  ColorFade &f = _fade[which];
  if (!setup_complete || _colorFadeMs == 0) {  // not animating yet, or fades turned off
    c = to;
    f.active = false;
    return;
  }
  if (f.active ? f.to == to : c == to)
    return;  // already there, or already heading there
  f.from = c;
  f.to = to;
  f.start = millis();
  f.active = true;
}

void Animated_Face::stepColors() {
  const unsigned long now = millis();
  for (int i = 0; i < FADE_COUNT; i++) {
    ColorFade &f = _fade[i];
    if (!f.active)
      continue;
    const float t = _colorFadeMs ? (float)(now - f.start) / _colorFadeMs : 1.0f;
    fadeColorRef(i) = get_color_gradient(f.from, f.to, t);
    if (t >= 1.0f)
      f.active = false;
  }
}

bool Animated_Face::colorFading() const {
  for (int i = 0; i < FADE_COUNT; i++)
    if (_fade[i].active) return true;
  return false;
}

void Animated_Face::setCuriosity(bool active, int interval, int variation) {
  idle = active;
  idleInterval = interval;
  idleIntervalVariation = variation;
}

void Animated_Face::setCuriosity(bool active) {
  idle = active;
}

void Animated_Face::setCuriosityOffsets(int width_change, int height_change) {
  idleWidthChange = width_change;
  idleHeightChange = height_change;
}

void Animated_Face::setPositionDistance(unsigned int distance) {
  idleDistance = distance;
}

void Animated_Face::setPosition(cardinal_direction direction) {
  // A blink in progress has NEXT.height pinned to 1. Moving the face must not overwrite it,
  // or the eye springs back open mid-blink (a visible flicker whenever the idle move and the
  // autoblinker overlap).
  const bool leftClosing = eyeClosing(LEFT);
  const bool rightClosing = eyeClosing(RIGHT);

  switch (direction) {
    case N:
      _faceCenter_xNext = (_screenWidth / 2);
      _faceCenter_yNext = (_screenHeight / 2) + idleDistance;
      _eyes[LEFT_NEXT].height = _eyes[LEFT_DEFAULT].height + idleHeightChange;
      _eyes[RIGHT_NEXT].height = _eyes[RIGHT_DEFAULT].height + idleHeightChange;
      _eyes[LEFT_NEXT].width = _eyes[LEFT_DEFAULT].width + idleWidthChange;
      _eyes[RIGHT_NEXT].width = _eyes[RIGHT_DEFAULT].width + idleWidthChange;
      break;
    case NE:
      _faceCenter_xNext = (_screenWidth / 2) + idleDistance;
      _faceCenter_yNext = (_screenHeight / 2) + idleDistance;
      _eyes[LEFT_NEXT].height = _eyes[LEFT_DEFAULT].height + (idleHeightChange / 2);
      _eyes[RIGHT_NEXT].height = _eyes[RIGHT_DEFAULT].height + (idleHeightChange / 2);
      _eyes[LEFT_NEXT].width = _eyes[LEFT_DEFAULT].width + (idleWidthChange / 2);
      _eyes[RIGHT_NEXT].width = _eyes[RIGHT_DEFAULT].width + (idleWidthChange / 2);
      break;
    case E:
      _faceCenter_xNext = (_screenWidth / 2) + idleDistance;
      _faceCenter_yNext = (_screenHeight / 2);
      _eyes[LEFT_NEXT].height = _eyes[LEFT_DEFAULT].height;
      _eyes[RIGHT_NEXT].height = _eyes[RIGHT_DEFAULT].height + idleHeightChange;
      _eyes[LEFT_NEXT].width = _eyes[LEFT_DEFAULT].width;
      _eyes[RIGHT_NEXT].width = _eyes[RIGHT_DEFAULT].width + idleWidthChange;
      break;
    case SE:
      _faceCenter_xNext = (_screenWidth / 2) + idleDistance;
      _faceCenter_yNext = (_screenHeight / 2) - idleDistance;
      _eyes[LEFT_NEXT].height = _eyes[LEFT_DEFAULT].height + (idleHeightChange / 2);
      _eyes[RIGHT_NEXT].height = _eyes[RIGHT_DEFAULT].height + (idleHeightChange / 2);
      _eyes[LEFT_NEXT].width = _eyes[LEFT_DEFAULT].width + (idleWidthChange / 2);
      _eyes[RIGHT_NEXT].width = _eyes[RIGHT_DEFAULT].width + (idleWidthChange / 2);
      break;
    case S:
      _faceCenter_xNext = (_screenWidth / 2);
      _faceCenter_yNext = (_screenHeight / 2) - idleDistance;
      _eyes[LEFT_NEXT].height = _eyes[LEFT_DEFAULT].height + idleHeightChange;
      _eyes[RIGHT_NEXT].height = _eyes[RIGHT_DEFAULT].height + idleHeightChange;
      _eyes[LEFT_NEXT].width = _eyes[LEFT_DEFAULT].width + idleWidthChange;
      _eyes[RIGHT_NEXT].width = _eyes[RIGHT_DEFAULT].width + idleWidthChange;
      break;
    case SW:
      _faceCenter_xNext = (_screenWidth / 2) - idleDistance;
      _faceCenter_yNext = (_screenHeight / 2) - idleDistance;
      _eyes[LEFT_NEXT].height = _eyes[LEFT_DEFAULT].height + (idleHeightChange / 2);
      _eyes[RIGHT_NEXT].height = _eyes[RIGHT_DEFAULT].height + (idleHeightChange / 2);
      _eyes[LEFT_NEXT].width = _eyes[LEFT_DEFAULT].width + (idleWidthChange / 2);
      _eyes[RIGHT_NEXT].width = _eyes[RIGHT_DEFAULT].width + (idleWidthChange / 2);
      break;
    case W:
      _faceCenter_xNext = (_screenWidth / 2) - idleDistance;
      _faceCenter_yNext = (_screenHeight / 2);
      _eyes[LEFT_NEXT].height = _eyes[LEFT_DEFAULT].height + idleHeightChange;
      _eyes[RIGHT_NEXT].height = _eyes[RIGHT_DEFAULT].height;
      _eyes[LEFT_NEXT].width = _eyes[LEFT_DEFAULT].width + idleWidthChange;
      _eyes[RIGHT_NEXT].width = _eyes[RIGHT_DEFAULT].width;
      break;
    case NW:
      _faceCenter_xNext = (_screenWidth / 2) - idleDistance;
      _faceCenter_yNext = (_screenHeight / 2) + idleDistance;
      _eyes[LEFT_NEXT].height = _eyes[LEFT_DEFAULT].height + (idleHeightChange / 2);
      _eyes[RIGHT_NEXT].height = _eyes[RIGHT_DEFAULT].height + (idleHeightChange / 2);
      _eyes[LEFT_NEXT].width = _eyes[LEFT_DEFAULT].width + (idleWidthChange / 2);
      _eyes[RIGHT_NEXT].width = _eyes[RIGHT_DEFAULT].width + (idleWidthChange / 2);
      break;
    default:
      _faceCenter_xNext = (_screenWidth / 2);
      _faceCenter_yNext = (_screenHeight / 2);
      _eyes[LEFT_NEXT].height = _eyes[LEFT_DEFAULT].height;
      _eyes[RIGHT_NEXT].height = _eyes[RIGHT_DEFAULT].height;
      _eyes[LEFT_NEXT].width = _eyes[LEFT_DEFAULT].width;
      _eyes[RIGHT_NEXT].width = _eyes[RIGHT_DEFAULT].width;
      break;
  }

  if (leftClosing) _eyes[LEFT_NEXT].height = 1;
  if (rightClosing) _eyes[RIGHT_NEXT].height = 1;
}

//*********************************************************************************************
//  MOUTH ADDITIONS
//*********************************************************************************************
void Animated_Face::addMouth(bool active) {
  mouthActive = active;
}

void Animated_Face::addMouth(bool active, int padding) {
  mouthActive = active;
  mouthPaddingNext = padding;
  mouthPaddingDefault = padding;
}

void Animated_Face::setMouthBorderRadius(int mouth) {
  mouthRadiusNext = mouth;
  mouthRadiusDefault = mouth;
}

void Animated_Face::setMouthWidth(int sizeX) {
  mouthWidthNext = sizeX;
  mouthWidthDefault = sizeX;
}

void Animated_Face::setMouthHeight(int sizeY) {
  mouthHeightNext = sizeY;
  mouthHeightDefault = sizeY;
}

void Animated_Face::setMouthPadding(int padding) {
  mouthPaddingNext = padding;
  mouthPaddingDefault = padding;
}

void Animated_Face::setMouthCurve(float curve) {
  if (!(curve >= -1.0f)) curve = curve < -1.0f ? -1.0f : 0.0f;  // NaN: straight
  if (curve > 1.0f) curve = 1.0f;
  _mouthCurveNext = (int)lroundf(curve * 1000.0f);
  _mouthCurved = true;
}

//*********************************************************************************************
//  PRE-CALCULATIONS AND ACTUAL DRAWINGS
//*********************************************************************************************
// Advances the animation one frame: idle wandering, face-centre easing, then the mouth and eyes.
// No drawing: tick() calls it, render() paints.
void Animated_Face::stepFace() {
  // Time since the last step. All easing below is based on it, so motion takes the same time
  // at any frame rate. _stepAlpha is the old per-frame blend (1 - _cur_value) at 20 ms.
  const unsigned long nowMs = millis();
  float dt = _lastStepMs ? (float)(nowMs - _lastStepMs) : 20.0f;
  _lastStepMs = nowMs;
  _stepDt = dt < 1.0f ? 1.0f : (dt > 60.0f ? 60.0f : dt);
  _stepAlpha = 1.0f - powf(_cur_value, _stepDt / 20.0f);
  stepColors();

  if (idle) {
    if (millis() >= idleAnimationTimer) {
      if ((uint8_t)random(100) < _idleMoveChance) {
        cardinal_direction selected = (cardinal_direction)random(9);
        setPosition(selected);
      } else {
        setPosition(C);
      }
      idleAnimationTimer = millis() + (idleInterval * 1000) + (random(idleIntervalVariation) * 1000);  // calculate next time for eyes repositioning
    }
  }

  // _faceCenter_x = (_faceCenter_x + _faceCenter_xNext) / 2;
  // _faceCenter_y = (_faceCenter_y + _faceCenter_yNext) / 2;

  // _faceCenter_x = _faceCenter_x + (abs(_faceCenter_xNext - _faceCenter_x) / _framedivisor);
  // _faceCenter_y = _faceCenter_y + (abs(_faceCenter_yNext - _faceCenter_y) / _framedivisor);

  _faceCenter_x += ((_faceCenter_xNext + _horizontal_padding) - _faceCenter_x) * _stepAlpha;
  _faceCenter_y += ((_faceCenter_yNext + _vertical_padding) - _faceCenter_y) * _stepAlpha;

  if (_tears)
    _tearPhase = (float)((nowMs - _tearStart) % TEAR_PERIOD_MS) / TEAR_PERIOD_MS;

  // A shake moves everything placed from the centre this step, without being eased into it.
  const int shakeX = shakeOffset(nowMs);
  _faceCenter_x += shakeX;
  if (mouthActive)
    stepMouth();
  stepEyes();
  _faceCenter_x -= shakeX;
}

void Animated_Face::setAnimiationSpeed(float value) {
  if (value >= 0.50 and value <= 0.99) {
    _cur_value = value;
    _nex_value = 1.0 - value;
  }
}



// One value moving to its target on a critically damped spring: it eases in and out, does not
// overshoot, and takes the same time at any frame rate (the step is cut into <= 8 ms pieces).
// omega (rad/s) sets the speed: it settles in about 4 / omega seconds. The state is kept as a
// float; the int is what the face draws with. If something else changed the int meanwhile
// (a setter), the spring restarts from it.
int Animated_Face::easeTo(Ease &e, int current, int target, float omega) {
  if (!e.init || current != e.last) {
    e.x = (float)current;
    e.v = 0;
    e.init = true;
  }
  const float dt = _stepDt * 0.001f;
  const int n = (int)(dt / 0.008f) + 1;
  const float h = dt / n;
  for (int i = 0; i < n; i++) {
    const float a = omega * omega * ((float)target - e.x) - 2.0f * omega * e.v;
    e.v += a * h;
    e.x += e.v * h;
  }
  if (fabsf((float)target - e.x) < 0.5f && fabsf(e.v) < 3.0f) {  // settled: land exactly
    e.x = (float)target;
    e.v = 0;
  }
  e.last = (int)lroundf(e.x);
  return e.last;
}

void Animated_Face::stepEyes() {
  // Speeds, rad/s. Lids and shapes take ~0.2 s to settle; a blink closes in ~0.1 s and opens in
  // ~0.15 s, as a real one does.
  const float W_SHAPE = 20.0f;
  const float W_LID = 22.0f;
  const float W_CLOSE = 48.0f;
  const float W_OPEN = 30.0f;

  for (int s = 0; s < 2; s++) {
    eyes &e = _eyes[s];
    const eyes &t = _eyes[s == LEFT ? LEFT_NEXT : RIGHT_NEXT];
    Ease *z = _ease[s];

    e.width = easeTo(z[0], e.width, t.width, W_SHAPE);
    const int hTarget = t.height + e.heightOffset;
    const int h = easeTo(z[1], e.height, hTarget, hTarget < e.height ? W_CLOSE : W_OPEN);
    e.height = h < 1 ? 1 : h;
    e.distanceCenterX = easeTo(z[2], e.distanceCenterX, t.distanceCenterX, W_SHAPE);
    e.distanceCenterY = easeTo(z[3], e.distanceCenterY, t.distanceCenterY, W_SHAPE);
    e.radius = easeTo(z[4], e.radius, t.radius, W_SHAPE);

    // Lids: the whole shape (slant corners, depth, height, rounding) moves together.
    for (int l = 0; l < 2; l++) {
      eyelid &d = e.lids[l];
      const eyelid &g = t.lids[l];
      Ease *y = z + 5 + l * 6;
      d.y1 = easeTo(y[0], d.y1, g.y1, W_LID);
      d.y2 = easeTo(y[1], d.y2, g.y2, W_LID);
      d.x3 = easeTo(y[2], d.x3, g.x3, W_LID);
      d.y3 = easeTo(y[3], d.y3, g.y3, W_LID);
      d.height = easeTo(y[4], d.height, g.height, W_LID);
      d.radius = easeTo(y[5], d.radius, g.radius, W_LID);
    }
  }

  surprisedEyePadding = easeTo(_easeSurprise, surprisedEyePadding, surprisedEyePaddingNext, W_SHAPE);


  // With a mouth the eyes are placed by their open height: it eases too, or they would jump
  // when a new height is set.
  for (int s = 0; s < 2; s++) {
    const int open = _eyes[s == LEFT ? LEFT_DEFAULT : RIGHT_DEFAULT].height;
    _openHeight[s] = setup_complete ? easeTo(_easeOpen[s], _openHeight[s], open, W_OPEN) : open;
  }

  //EYE Coordinates Default prior to modifications
  if (!mouthActive) {
    // Left eye
    _eyes[LEFT].cX = _faceCenter_x - (_eyes[LEFT].width + _eyes[LEFT].distanceCenterX);
    _eyes[LEFT].cY = _faceCenter_y - (_eyes[LEFT].height / 2);
    // Right eye
    _eyes[RIGHT].cX = _faceCenter_x + _eyes[RIGHT].distanceCenterX + 1;
    _eyes[RIGHT].cY = _faceCenter_y - (_eyes[RIGHT].height / 2);
  } else {
    _eyes[LEFT].cX = _faceCenter_x - (_eyes[LEFT].width + _eyes[LEFT].distanceCenterX);
    _eyes[LEFT].cY = _faceCenter_y - (_openHeight[LEFT] - (_openHeight[LEFT] - _eyes[LEFT].height) / 2) - _padding;
    // Right eye
    _eyes[RIGHT].cX = _faceCenter_x + (_eyes[RIGHT].distanceCenterX + 1);
    _eyes[RIGHT].cY = _faceCenter_y - (_openHeight[RIGHT] - (_openHeight[RIGHT] - _eyes[RIGHT].height) / 2) - _padding;
  }

  // Open eyes again after closing them
  if (_eyes[LEFT].open && _eyes[LEFT].blinking) {
    if (_eyes[LEFT].height <= 1 + _eyes[LEFT].heightOffset + _blinkShutMargin(LEFT)) {
      _eyes[LEFT_NEXT].height = _eyes[LEFT_DEFAULT].height;
      _eyes[LEFT].blinking = false;
    }
  }
  if (_eyes[RIGHT].open && _eyes[RIGHT].blinking) {
    if (_eyes[RIGHT].height <= 1 + _eyes[RIGHT].heightOffset + _blinkShutMargin(RIGHT)) {
      _eyes[RIGHT_NEXT].height = _eyes[RIGHT_DEFAULT].height;
      _eyes[RIGHT].blinking = false;
    }
  }

  if (autoblinker) {
    if (millis() >= blinktimer) {
      blink();
      if (!_doubleBlink && random(5) == 0) {
        _doubleBlink = true;  // a second blink right after the first, as people do
        blinktimer = millis() + 280;
      } else {
        _doubleBlink = false;
        blinktimer = millis() + (blinkInterval * 1000) + (random(blinkIntervalVariation) * 1000);  // calculate next time for blinking
      }
    }
  }

}

//*********************************************************************************************
//  MOUTH FUNCTIONS
//*********************************************************************************************
void Animated_Face::setMouthCrosshair(bool active) {
  mouthCrosshair = active;
}

void Animated_Face::stepMouth() {

  mouthLx = _faceCenter_x;
  mouthLy = _faceCenter_y + mouthPaddingDefault;

  mouthWidth = (mouthWidth + mouthWidthNext) / 2;
  mouthHeight = (mouthHeight + mouthHeightNext) / 2;
  mouthRadius = (mouthRadius + mouthRadiusNext) / 2;
  mouthPadding = (mouthPadding + mouthPaddingNext) / 2;

  // mouth_sad = 0;
  // mouth_surprised = 0;

  if (mouth_surprised) {
    surprisedPaddingNext = 8;
    mouthRadiusNext = mouthRadiusDefault + 10;
  } else {
    surprisedPaddingNext = 0;
    mouthRadiusNext = mouthRadiusDefault;
  }

  if (mouth_happy) {
    topMouthRadius = 0;
    topMouthLipNext = mouthHeight / 2;
  } else {
    topMouthLipNext = 0;
    topMouthRadius = mouthRadiusDefault;
  }

  if (mouth_sad) {
    bottomMouthLipNext = ((4 * mouthHeight) / 5) + 2;
  } else {
    bottomMouthLipNext = 0;
  }

  if (!mouth_happy && !mouth_surprised && !mouth_sad) {
    topMouthLipNext = ((4 * mouthHeight) / 5) * (255 - _mouthOpen) / 255;
  }


  // Ease toward the target, at least a pixel per step: a plain int += diff * alpha stops
  // short (at a gap of 3 px with alpha 0.25), which left a strip of a frown's mouth showing.
  auto approach = [this](int &v, int target) {
    const int d = target - v;
    int step = (int)(d * _stepAlpha);
    if (step == 0 && d != 0) step = d > 0 ? 1 : -1;
    v += step;
  };
  approach(surprisedPadding, surprisedPaddingNext);
  approach(topMouthLip, topMouthLipNext);
  approach(bottomMouthLip, bottomMouthLipNext);

  _mouthCurve = easeTo(_easeCurve, _mouthCurve, _mouthCurveNext, 20.0f);
  _mouthCurveOpen = easeTo(_easeCurveOpen, _mouthCurveOpen, _mouthOpen * 1000 / 255, 30.0f);
}

//*********************************************************************************************
//  ADDITIONAL TEST FUNCTIONS
//*********************************************************************************************
void Animated_Face::set_eye_lid_position(bool eye, bool side, int y1, int y2, int x3, int y3, int height, int radius) {
  if (!eye) {
    _eyes[LEFT_NEXT].lids[side].y1 = y1;
    _eyes[LEFT_NEXT].lids[side].y2 = y2;
    _eyes[LEFT_NEXT].lids[side].x3 = x3;
    _eyes[LEFT_NEXT].lids[side].y3 = y3;
    _eyes[LEFT_NEXT].lids[side].height = height;
    _eyes[LEFT_NEXT].lids[side].radius = radius;
  } else {
    _eyes[RIGHT_NEXT].lids[side].y1 = y1;
    _eyes[RIGHT_NEXT].lids[side].y2 = y2;
    _eyes[RIGHT_NEXT].lids[side].x3 = x3;
    _eyes[RIGHT_NEXT].lids[side].y3 = y3;
    _eyes[RIGHT_NEXT].lids[side].height = height;
    _eyes[RIGHT_NEXT].lids[side].radius = radius;
  }
}

void Animated_Face::setEyelid(int eye, int lid, float outer, float inner, float cover, float rounding) {
  if ((eye != LEFT && eye != RIGHT) || (lid != TOP && lid != BOTTOM))
    return;
  const int h = openEyeHeight(eye);
  auto depth = [h](float v) -> int { return !(v > 0.0f) ? 0 : v > 1.0f ? h : (int)lroundf(v * h); };  // NaN: 0
  const int o = depth(outer), i = depth(inner);
  // More rounding than half the cover changes nothing, so h is limit enough.
  const float r = rounding * openEyeRadius(eye);
  const int round = !(r > 0.0f) ? 0 : r > h ? h : (int)lroundf(r);
  set_eye_lid_position(eye == RIGHT, lid == BOTTOM, eye == LEFT ? o : i, eye == LEFT ? i : o, 0, 0, depth(cover), round);
}

void Animated_Face::setCrosshair(bool active) {
  cross_hair = active;
}

//*********************************************************************************************
//  RENDERING
//
//  Eyes first, then the lids and mouth lips painted in the background colour on top, all
//  through a FaceCanvas (src/canvas/), so no graphics library is tied in here.
//  takeDirty() reports what moved so only those rects need repainting, not the whole panel.
//*********************************************************************************************
#include <math.h>
#include <string.h>

static inline FaceRect zr(int x, int y, int w, int h) {
  return FaceRect{(int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h};
}

void Animated_Face::roundRect(FaceCanvas &c, int x, int y, int w, int h, int radius, uint16_t color) {
  if (w <= 0 || h <= 0)
    return;
  const int limit = (w < h ? w : h) / 2;
  c.fillRoundRect(x, y, w, h, radius < 0 ? 0 : radius > limit ? limit : radius, color);
}

void Animated_Face::roundRect(FaceCanvas &c, int x, int y, int w, int h, int radius, const FaceGradient &g,
                              const FaceRect &box) {
  if (g.isSolid()) {
    roundRect(c, x, y, w, h, radius, g.c0);
    return;
  }
  if (w <= 0 || h <= 0)
    return;
  const int limit = (w < h ? w : h) / 2;
  c.fillRoundRectGradient(x, y, w, h, radius < 0 ? 0 : radius > limit ? limit : radius, g, box);
}

void Animated_Face::render(FaceCanvas &c, int ox, int oy) {
  c.clear(backgroundColor());  // the whole target, or just the area being repainted
  if (mouthActive)
    renderMouth(c, ox, oy);
  renderEyes(c, ox, oy);
  renderTears(c, ox, oy);
  renderCrosshairs(c, ox, oy);
}

void Animated_Face::renderEyes(FaceCanvas &c, int ox, int oy) {
  const int sides = cyclops ? 1 : 2;
  const uint16_t bg = backgroundColor();

  // Basic eye shapes
  for (int s = 0; s < sides; s++) {
    const eyes &e = _eyes[s];
    const int x = ox + e.cX, y = oy + e.cY - surprisedEyePadding;
    const int h = e.height + (2 * surprisedEyePadding);
    // A gradient runs across the eye's full open height, so it holds still while it blinks.
    const int openH = _eyes[s == LEFT ? LEFT_DEFAULT : RIGHT_DEFAULT].height + (2 * surprisedEyePadding);
    const FaceRect box = {(int16_t)x, (int16_t)(y + h / 2 - openH / 2), (int16_t)e.width, (int16_t)openH};
    roundRect(c, x, y, e.width, h, e.radius, eyeColor(s), box);
  }

  // Lids: one background-coloured polygon each, painted over the eye
  if (surprise || cyclops)
    return;
  for (int s = 0; s < 2; s++) {
    const eyes &e = _eyes[s];
    renderLid(c, e, TOP, ox + e.cX, oy + e.cY, bg);
    renderLid(c, e, BOTTOM, ox + e.cX, oy + e.cY, bg);
  }
}

// The lid is described as a depth profile across the eye: for each column u (0 = the eye's
// left side), how far in from the lid's edge it reaches. The polygon runs along the lid's
// edge (just outside the eye) left to right and back along that profile. The profile is
// sampled where its shape changes: the band's inner corner arcs, the slant's apex, and where
// the slant crosses the band; in between it is straight, so the polygon is exact there.
void Animated_Face::renderLid(FaceCanvas &c, const eyes &e, int side, int x, int y, uint16_t bg) {
  const eyelid &l = e.lids[side];
  const int w = e.width;
  if (w <= 0)
    return;

  // Band, spanning columns -1 .. w + 1 (one pixel past each side of the eye).
  const int H = l.height > 0 ? l.height : 0;
  int r = l.radius < 0 ? 0 : l.radius;
  const int rMax = ((w + 2) < H ? (w + 2) : H) / 2;
  if (r > rMax) r = rMax;
  // Slant: a straight edge between the corners, with a peak only where y3 is set.
  const bool peak = l.y3 > 0;
  const bool slant = peak || l.y1 > 0 || l.y2 > 0;
  const int x3 = l.x3 < 0 ? 0 : l.x3 > w ? w : l.x3;

  // How far a corner arc of radius r is from the band's straight edge, uu px in from its end.
  auto arc = [r](int uu) -> float {
    if (uu >= r) return 0.0f;
    const float d = (float)(r - uu);
    return (float)r - sqrtf((float)(r * r) - d * d);
  };
  auto bandUU = [w](int u) { return (u + 1) < (w + 1 - u) ? (u + 1) : (w + 1 - u); };
  // A top band covers H rows starting at the edge row, so it reaches depth H - 1.
  const int bandDepth = side == TOP ? H - 1 : H;
  auto bandFar = [&](int u) -> float { return H > 0 ? (float)bandDepth - arc(bandUU(u)) : 0.0f; };
  auto slantAt = [&](int u) -> float {
    if (!slant) return 0.0f;
    const int uc = u < 0 ? 0 : u > w ? w : u;
    const float base = lerp((float)l.y1, (float)l.y2, (float)uc / w);
    if (!peak) return base > 0 ? base : 0.0f;
    float apex;
    if (uc <= x3) apex = x3 == 0 ? (float)l.y3 : lerp((float)l.y1, (float)l.y3, (float)uc / x3);
    else apex = x3 == w ? (float)l.y3 : lerp((float)l.y3, (float)l.y2, (float)(uc - x3) / (w - x3));
    const float d = base > apex ? base : apex;
    return d > 0 ? d : 0.0f;
  };

  // Columns to sample.
  int us[24];
  int nu = 0;
  auto addU = [&](float u) {
    const int ui = (int)lroundf(u);
    if (ui >= -1 && ui <= w + 1 && nu < 24) us[nu++] = ui;
  };
  addU(-1);
  addU(0);
  if (peak) addU(x3);
  addU(w);
  addU(w + 1);
  if (r > 0) {
    const float steps[] = {0.134f, 0.5f, 1.0f};  // 1 - cos(30, 60, 90 degrees)
    for (float f : steps) {
      addU(-1 + r * f);
      addU(w + 1 - r * f);
    }
  }
  if (slant && H > 0) {  // where each straight piece of the slant crosses the band
    const float ps[3][4] = {{0, (float)l.y1, (float)x3, (float)l.y3},
                            {(float)x3, (float)l.y3, (float)w, (float)l.y2},
                            {0, (float)l.y1, (float)w, (float)l.y2}};
    for (int k = peak ? 0 : 2; k < 3; k++) {
      const float *p = ps[k];
      if (p[3] != p[1] && p[2] != p[0]) {
        const float t = ((float)H - p[1]) / (p[3] - p[1]);
        if (t > 0 && t < 1) addU(lerp(p[0], p[2], t));
      }
    }
  }
  for (int i = 1; i < nu; i++)  // sort, then drop repeats
    for (int j = i; j > 0 && us[j - 1] > us[j]; j--) {
      const int t = us[j];
      us[j] = us[j - 1];
      us[j - 1] = t;
    }
  int k = 0;
  for (int i = 0; i < nu; i++)
    if (k == 0 || us[i] != us[k - 1]) us[k++] = us[i];
  nu = k;

  // Depth -> screen row. The lid's edge sits one pixel outside the eye, as before.
  const int maxDepth = e.height + 1;  // stay inside eyeRect(), even while the eye blinks
  auto row = [&](float d) {
    const int di = d <= 0 ? 0 : d >= maxDepth ? maxDepth : (int)lroundf(d);
    return side == TOP ? y - 1 + di : y + e.height - di;
  };

  float far[24];
  bool any = false;
  for (int i = 0; i < nu; i++) {
    const float s = slantAt(us[i]);
    const float bf = bandFar(us[i]);
    far[i] = s > bf ? s : bf;
    if (far[i] >= 1.0f) any = true;
  }
  if (!any)
    return;

  FacePoint pts[FaceCanvas::MAX_POLY];
  int n = 0;
  auto add = [&](int px, int py) {
    const FacePoint p{(int16_t)px, (int16_t)py};
    if (n > 0 && pts[n - 1].x == p.x && pts[n - 1].y == p.y) return;
    if (n > 1) {  // drop the middle point of three in a straight line
      const FacePoint &a = pts[n - 2], &b = pts[n - 1];
      if ((long)(b.x - a.x) * (p.y - b.y) == (long)(b.y - a.y) * (p.x - b.x)) {
        pts[n - 1] = p;
        return;
      }
    }
    if (n < FaceCanvas::MAX_POLY) pts[n++] = p;
  };
  add(x - 1, row(0));  // along the edge...
  add(x + w + 1, row(0));
  for (int i = nu - 1; i >= 0; i--) add(x + us[i], row(far[i]));  // ...and back along the profile
  if (n >= 3)
    c.fillPolygon(pts, n, bg);
}

// The mouth of setMouthCurve(): one polygon around a bent centre line. Closed it is a line a
// fifth of the mouth's height thick with rounded ends; opening it adds an ellipse up to the
// full height. The curve lifts the ends and lowers the middle (or the reverse) by up to a
// quarter of the height each, so nothing goes further than that outside the mouth's box.
void Animated_Face::renderCurvedMouth(FaceCanvas &c, int ox, int oy) {
  const float hw = mouthWidth / 2.0f, H = (float)mouthHeight;
  if (mouthWidth < 2 || mouthHeight < 1)
    return;
  const float cx = ox + mouthLx, cy = oy + mouthLy + H / 2;
  const float bend = _mouthCurve / 1000.0f * H / 4;
  const float line = H / 10 > 1.0f ? H / 10 : 1.0f;  // half its thickness
  const float open = _mouthCurveOpen / 1000.0f * (H / 2 - line);
  const float cap = line < hw ? line : hw;  // length of the rounded end

  static constexpr int N = 23;  // points along each lip: 2 * N <= MAX_POLY
  static_assert(2 * N <= FaceCanvas::MAX_POLY, "too many points for one polygon");
  FacePoint pts[2 * N];
  for (int i = 0; i < N; i++) {
    const float u = -cosf(3.14159265f * i / (N - 1));  // -1 .. 1, closer together at the ends
    const float mid = cy + bend * (1.0f - 2.0f * u * u);
    const float e = 1.0f - u * u;
    const float ellipse = e > 0 ? sqrtf(e) : 0.0f;
    const float in = (1.0f - fabsf(u)) * hw / cap;  // 0 at the tip, 1 where the rounding ends
    const float lip = in >= 1.0f ? line : line * sqrtf(in * (2.0f - in));
    const float half = lip + (open > 0 ? open * ellipse : 0.0f);
    const int16_t x = (int16_t)lroundf(cx + u * hw);
    pts[i] = FacePoint{x, (int16_t)lroundf(mid - half)};
    pts[2 * N - 1 - i] = FacePoint{x, (int16_t)lroundf(mid + half)};
  }
  c.fillPolygon(pts, 2 * N, _mouthColor);
}

void Animated_Face::renderMouth(FaceCanvas &c, int ox, int oy) {
  if (_mouthCurved) {
    renderCurvedMouth(c, ox, oy);
    return;
  }
  const uint16_t bg = backgroundColor();
  const int x = ox + mouthLx - (mouthWidth / 2);
  const int y = oy + mouthLy;

  // Default mouth
  roundRect(c, x, y - surprisedPaddingNext, mouthWidth, mouthHeight + (2 * surprisedPaddingNext), mouthRadius, _mouthColor);
  // Top expression
  roundRect(c, x - 1, y, mouthWidth + 2, topMouthLip, topMouthRadius, bg);
  // Bottom expression (frown): the mirror of the neutral mouth. A cover from below whose
  // rounded top corners let the mouth's ends curve down, leaving a downturned line. Its lower
  // part is square, so the mouth's own rounded bottom corners are covered completely.
  if (bottomMouthLip > 0) {
    const int top = y + (mouthHeight / 5);
    roundRect(c, x - 1, top, mouthWidth + 2, bottomMouthLip, topMouthRadius, bg);
    const int r = topMouthRadius < bottomMouthLip ? topMouthRadius : bottomMouthLip;
    roundRect(c, x - 1, top + r, mouthWidth + 2, bottomMouthLip - r, 0, bg);
  }
}

void Animated_Face::renderCrosshairs(FaceCanvas &c, int ox, int oy) {
  if (cross_hair) {
    const int x = ox + (int)_faceCenter_x, y = oy + (int)_faceCenter_y;
    c.drawLine(x - 5, y, x + 5, y, RGB565(242, 242, 33));
    c.drawLine(x, y - 5, x, y + 5, RGB565(242, 242, 33));
  }
  if (mouthCrosshair && mouthActive) {
    const int x = ox + mouthLx, y = oy + mouthLy;
    c.drawLine(x - 5, y, x + 5, y, RGB565(255, 196, 0));
    c.drawLine(x, y - 5, x, y + 5, RGB565(255, 196, 0));
  }
}

// Bounding boxes of what render() paints for each part, with a margin for the 1-2 px the
// lids overshoot by.
FaceRect Animated_Face::eyeRect(int side) const {
  if (side == RIGHT && cyclops)
    return zr(0, 0, 0, 0);
  const eyes &e = _eyes[side];
  const FaceRect r = zr(e.cX - 2, e.cY - surprisedEyePadding - 2, e.width + 4, e.height + (2 * surprisedEyePadding) + 4);
  if (!_tears)
    return r;
  // and the tears falling below it
  const FaceRect t = tearColumn(side);
  const int x0 = r.x < t.x ? r.x : t.x, y0 = r.y < t.y ? r.y : t.y;
  const int x1 = r.x + r.w > t.x + t.w ? r.x + r.w : t.x + t.w;
  const int y1 = r.y + r.h > t.y + t.h ? r.y + r.h : t.y + t.h;
  return zr(x0, y0, x1 - x0, y1 - y0);
}

FaceRect Animated_Face::eyeBounds(int side) const {
  if (!hasEye(side))
    return FaceRect{0, 0, 0, 0};
  const eyes &e = _eyes[side];
  const int openH = _eyes[side == LEFT ? LEFT_DEFAULT : RIGHT_DEFAULT].height;
  return FaceRect{(int16_t)e.cX, (int16_t)(e.cY + e.height / 2 - openH / 2), (int16_t)e.width, (int16_t)openH};
}

int Animated_Face::eyeAt(int x, int y, int margin) const {
  int best = -1, bestDist = 0x7fffffff;
  for (int side = LEFT; side <= RIGHT; side++) {
    if (!hasEye(side))
      continue;
    const FaceRect b = eyeBounds(side);
    if (x < b.x - margin || x >= b.x + b.w + margin || y < b.y - margin || y >= b.y + b.h + margin)
      continue;
    const int d = abs(x - (b.x + b.w / 2));
    if (d < bestDist) {
      bestDist = d;
      best = side;
    }
  }
  return best;
}

FaceRect Animated_Face::mouthRect() const {
  if (!mouthActive)
    return zr(0, 0, 0, 0);
  if (_mouthCurved) {  // the curve reaches a quarter of the height outside the box
    const int m = mouthHeight / 4 + 3;
    return zr(mouthLx - (mouthWidth / 2) - 2, mouthLy - m, mouthWidth + 5, mouthHeight + 2 * m);
  }
  return zr(mouthLx - (mouthWidth / 2) - 2, mouthLy - surprisedPaddingNext - 2, mouthWidth + 4, mouthHeight + (2 * surprisedPaddingNext) + 4);
}

void Animated_Face::snapEye(int side, int *o) const {
  memset(o, 0, EYE_SNAP * sizeof(int));
  const eyes &e = _eyes[side];
  o[0] = e.cX;
  o[1] = e.cY;
  o[2] = e.width;
  o[3] = e.height;
  o[4] = e.radius;
  o[5] = e.color;
  o[23] = e.color2;
  o[24] = e.gradient;
  o[25] = _tears;
  o[26] = _tears ? (int)(_tearPhase * 10000) : 0;
  o[27] = _tears ? _tearColor : 0;
  o[6] = e.blinking;
  o[7] = surprise;
  o[8] = surprisedEyePadding;
  o[9] = cyclops;
  o[10] = backgroundColor();
  for (int l = 0; l < 2; l++) {
    int *p = o + 11 + l * 6;
    p[0] = e.lids[l].y1;
    p[1] = e.lids[l].y2;
    p[2] = e.lids[l].x3;
    p[3] = e.lids[l].y3;
    p[4] = e.lids[l].height;
    p[5] = e.lids[l].radius;
  }
}

void Animated_Face::snapMouth(int *o) const {
  memset(o, 0, MOUTH_SNAP * sizeof(int));
  o[0] = mouthActive;
  o[1] = mouthLx;
  o[2] = mouthLy;
  o[3] = mouthWidth;
  o[4] = mouthHeight;
  o[5] = mouthRadius;
  o[6] = topMouthLip;
  o[7] = bottomMouthLip;
  o[8] = topMouthRadius;
  o[9] = surprisedPaddingNext;
  o[10] = _mouthColor;
  o[11] = backgroundColor();
  o[12] = _mouthCurved;
  o[13] = _mouthCurved ? _mouthCurve : 0;
  o[14] = _mouthCurved ? _mouthCurveOpen : 0;
}

uint8_t Animated_Face::takeDirty(FaceRect *out, uint8_t max) {
  uint8_t n = 0;
  auto add = [&](const FaceRect &r) {
    if (!r.empty() && n < max)
      out[n++] = r;
  };
  const FaceRect full = zr(0, 0, _screenWidth, _screenHeight);

  // Debug overlays aren't worth tracking: repaint everything while one is on.
  if (cross_hair || mouthCrosshair) {
    _snapValid = false;
    add(full);
    return n;
  }

  int eyeNow[2][EYE_SNAP];
  int mouthNow[MOUTH_SNAP];
  snapEye(LEFT, eyeNow[0]);
  snapEye(RIGHT, eyeNow[1]);
  snapMouth(mouthNow);
  const FaceRect rectNow[3] = {eyeRect(LEFT), eyeRect(RIGHT), mouthRect()};

  // A new background colour shows everywhere, not only where the face is.
  if (_snapValid && backgroundColor() != _snapBg)
    _snapValid = false;

  if (!_snapValid) {
    add(full);
  } else {
    const bool changed[3] = {
      memcmp(eyeNow[0], _snapEye[0], sizeof(eyeNow[0])) != 0,
      memcmp(eyeNow[1], _snapEye[1], sizeof(eyeNow[1])) != 0,
      memcmp(mouthNow, _snapMouth, sizeof(mouthNow)) != 0,
    };
    for (int i = 0; i < 3; i++) {
      if (!changed[i])
        continue;
      add(_snapRect[i]);  // where it was, to erase it
      if (rectNow[i] != _snapRect[i])
        add(rectNow[i]);  // where it is now
    }
  }

  memcpy(_snapEye, eyeNow, sizeof(_snapEye));
  memcpy(_snapMouth, mouthNow, sizeof(_snapMouth));
  for (int i = 0; i < 3; i++)
    _snapRect[i] = rectNow[i];
  _snapBg = backgroundColor();
  _snapValid = true;
  return n;
}
