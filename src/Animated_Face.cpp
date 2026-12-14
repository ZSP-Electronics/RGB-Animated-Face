#include "Animated_Face.h"

Animated_Face::Animated_Face(int width, int height) {
  _screenWidth = _prevScreenWidth = width;
  _screenHeight = _prevScreenHeight = height;
}

Animated_Face::Animated_Face() {}


//*********************************************************************************************
//  GENERAL METHODS
//*********************************************************************************************

#if ZGFX_AVAILABLE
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
  stepFace();
  fpsTimer = millis();
  setup_complete = true;
  return true;
}
#endif

void Animated_Face::init() {

  // Init Display
  // canvasGfx->begin();
  // canvasGfx->fillScreen(_bgColor);
  // canvasGfx->flush();
  //canvasGfx->setDirectUseColorIndex(true);
  //eyeLheightCurrent = 1;    // start with closed eyes
  //eyeRheightCurrent = 1;    // start with closed eyes
  //setFramerate(frameRate);  // calculate frame interval based on defined frameRate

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
    _eyes[i].color = _eyeColorDefault;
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

  // #ifdef FACE_DEBUG
  //   debug();
  // #endif

  // Init Touch
  // if (touch) {
  //   _touchDrv = touch;
  //   _touchDrv->init();
  // }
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
  _eyes[LEFT_NEXT].height = both;
  _eyes[RIGHT_NEXT].height = both;
  _eyes[LEFT_DEFAULT].height = both;
  _eyes[RIGHT_DEFAULT].height = both;

  if (!setup_complete) {
    _eyes[LEFT].height = both;
    _eyes[RIGHT].height = both;
  }
}

void Animated_Face::setEyeHeight(int leftEye, int rightEye) {
  _eyes[LEFT_NEXT].height = leftEye;
  _eyes[RIGHT_NEXT].height = rightEye;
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
  _eyes[LEFT].color = _eyes[RIGHT].color = color;
}

void Animated_Face::setEyeColor(uint16_t l_color, uint16_t r_color) {
  _eyes[LEFT].color = l_color;
  _eyes[RIGHT].color = r_color;
}

void Animated_Face::setBGColor(uint16_t color) {
  _bgColor = color;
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
  const bool leftClosing = _eyes[LEFT].blinking && _eyes[LEFT_NEXT].height <= 1;
  const bool rightClosing = _eyes[RIGHT].blinking && _eyes[RIGHT_NEXT].height <= 1;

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

  if (mouthActive)
    stepMouth();
  stepEyes();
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
    _eyes[LEFT].cY = _faceCenter_y - (_eyes[LEFT_DEFAULT].height - (_eyes[LEFT_DEFAULT].height - _eyes[LEFT].height) / 2) - _padding;
    // Right eye
    _eyes[RIGHT].cX = _faceCenter_x + (_eyes[RIGHT].distanceCenterX + 1);
    _eyes[RIGHT].cY = _faceCenter_y - (_eyes[RIGHT_DEFAULT].height - (_eyes[RIGHT_DEFAULT].height - _eyes[RIGHT].height) / 2) - _padding;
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


  surprisedPadding += (surprisedPaddingNext - surprisedPadding) * _stepAlpha;
  topMouthLip += (topMouthLipNext - topMouthLip) * _stepAlpha;
  bottomMouthLip += (bottomMouthLipNext - bottomMouthLip) * _stepAlpha;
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


void Animated_Face::setCrosshair(bool active) {
  cross_hair = active;
}

int Animated_Face::eyeAt(int x, int y, int margin) const {
  int best = -1;
  int bestDist = 0x7fffffff;
  for (int side = 0; side < 2; side++) {
    if (side == RIGHT && cyclops) continue;
    const eyes &e = _eyes[side];
    const int defH = _eyes[side == LEFT ? LEFT_DEFAULT : RIGHT_DEFAULT].height;
    const int top = e.cY + e.height / 2 - defH / 2 - margin;
    if (x < e.cX - margin || x >= e.cX + e.width + margin || y < top || y >= top + defH + 2 * margin) continue;
    const int d = abs(x - (e.cX + e.width / 2));
    if (d < bestDist) {
      bestDist = d;
      best = side;
    }
  }
  return best;
}

//*********************************************************************************************
//  zGFX BACKEND
//
//  Same shapes as the TFT_eSPI path (eyes first, then the lids and mouth lips painted in the
//  background colour on top), drawn into whatever canvas and clip the zgfx::Screen hands over.
//  takeDirty() reports what moved so only those rects are repainted, not the whole panel.
//*********************************************************************************************
#if ZGFX_AVAILABLE
#include <string.h>

static inline zgfx::Rect zr(int x, int y, int w, int h) {
  return zgfx::Rect{(int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h};
}

void Animated_Face::render(zgfx::Canvas &c, int ox, int oy) {
  c.clear(backgroundColor());  // the clip rect: the whole canvas, or just the dirty area
  if (mouthActive)
    renderMouth(c, ox, oy);
  renderEyes(c, ox, oy);
  renderCrosshairs(c, ox, oy);
}

void Animated_Face::renderEyes(zgfx::Canvas &c, int ox, int oy) {
  const int sides = cyclops ? 1 : 2;
  const uint16_t bg = backgroundColor();

  // Basic eye shapes
  for (int s = 0; s < sides; s++) {
    const eyes &e = _eyes[s];
    c.fillRoundRect(zr(ox + e.cX, oy + e.cY - surprisedEyePadding, e.width, e.height + (2 * surprisedEyePadding)), e.radius, e.color);
  }

  // Lids: a rounded rect cut from the top/bottom plus a triangle for the slanted lids
  if (surprise || cyclops)
    return;
  for (int s = 0; s < 2; s++) {
    const eyes &e = _eyes[s];
    const int x = ox + e.cX;
    const int y = oy + e.cY;

    // TOP
    c.fillRoundRect(zr(x - 1, y - 1, e.width + 2, e.lids[TOP].height), e.lids[TOP].radius, bg);
    c.fillTriangle(x, y + e.lids[TOP].y1 - 1, x + e.width, y + e.lids[TOP].y2 - 1, x + e.lids[TOP].x3, y + e.lids[TOP].y3 - 1, bg);

    // BOTTOM
    c.fillRoundRect(zr(x - 1, y + e.height - e.lids[BOTTOM].height, e.width + 2, e.lids[BOTTOM].height + 2), e.lids[BOTTOM].radius, bg);
    c.fillTriangle(x, y + e.lids[BOTTOM].y1 - 1, x + e.width, y + e.lids[BOTTOM].y2 - 1, x + e.lids[BOTTOM].x3, y + e.lids[BOTTOM].y3 - 1, bg);
  }
}

void Animated_Face::renderMouth(zgfx::Canvas &c, int ox, int oy) {
  const uint16_t bg = backgroundColor();
  const int x = ox + mouthLx - (mouthWidth / 2);
  const int y = oy + mouthLy;

  // Default mouth
  c.fillRoundRect(zr(x, y - surprisedPaddingNext, mouthWidth, mouthHeight + (2 * surprisedPaddingNext)), mouthRadius, _mouthColor);
  // Top expression
  c.fillRoundRect(zr(x - 1, y, mouthWidth + 2, topMouthLip), topMouthRadius, bg);
  // Bottom expression
  c.fillRoundRect(zr(x - 1, y + (mouthHeight / 5), mouthWidth + 2, bottomMouthLip), topMouthRadius, bg);
}

void Animated_Face::renderCrosshairs(zgfx::Canvas &c, int ox, int oy) {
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
zgfx::Rect Animated_Face::eyeRect(int side) const {
  if (side == RIGHT && cyclops)
    return zr(0, 0, 0, 0);
  const eyes &e = _eyes[side];
  return zr(e.cX - 2, e.cY - surprisedEyePadding - 2, e.width + 4, e.height + (2 * surprisedEyePadding) + 4);
}

zgfx::Rect Animated_Face::mouthRect() const {
  if (!mouthActive)
    return zr(0, 0, 0, 0);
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
}

uint8_t Animated_Face::takeDirty(zgfx::Rect *out, uint8_t max) {
  uint8_t n = 0;
  auto add = [&](const zgfx::Rect &r) {
    if (!r.empty() && n < max)
      out[n++] = r;
  };
  const zgfx::Rect full = zr(0, 0, _screenWidth, _screenHeight);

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
  const zgfx::Rect rectNow[3] = {eyeRect(LEFT), eyeRect(RIGHT), mouthRect()};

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
      if (!(rectNow[i] == _snapRect[i]))
        add(rectNow[i]);  // where it is now
    }
  }

  memcpy(_snapEye, eyeNow, sizeof(_snapEye));
  memcpy(_snapMouth, mouthNow, sizeof(_snapMouth));
  for (int i = 0; i < 3; i++)
    _snapRect[i] = rectNow[i];
  _snapValid = true;
  return n;
}
#endif  // ZGFX_AVAILABLE
