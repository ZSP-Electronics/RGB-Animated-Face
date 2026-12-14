#ifndef ANIMATED_FACE_H
#define ANIMATED_FACE_H

#include <Arduino.h>

// Colour names used by the face defaults (RGB565).
#define RED 0xF800
#define GREEN 0x07E0
#define BLUE 0x001F
#define WHITE 0xFFFF
#define BLACK 0x0000
#define YELLOW 0xFFE0
#define CYAN 0x07FF
#define MAGENTA 0xF81F
#define ORANGE 0xFC00
#define PINK 0xF81F
#define PURPLE 0x780F

// The face owns no drawing target and knows no graphics library: it draws through a
// FaceCanvas handed to render(). Adapters for real targets are in src/canvas/.
#include "canvas/FaceCanvas.h"

#ifndef RGB565
  #define RGB565(r, g, b) ((uint16_t)((((r)&0xF8) << 8) | (((g)&0xFC) << 3) | ((b) >> 3)))
#endif

//#define FACE_DEBUG

// For Identifying eye numbers
#define LEFT 0
#define RIGHT 1
#define LEFT_NEXT 2
#define RIGHT_NEXT 3
#define LEFT_DEFAULT 4
#define RIGHT_DEFAULT 5

#define TOP 0
#define BOTTOM 1

enum cardinal_direction {
  N,
  NE,
  E,
  SE,
  S,
  SW,
  W,
  NW,
  C,
};

// Shape of the mouth (with addMouth). The face eases from one to the next.
enum class MouthShape : uint8_t {
  Neutral,    // a closed smile line; setMouthOpen() opens it
  Smile,      // the lower half of the mouth: a wide smile
  Frown,      // the neutral line upside down: a sad, downturned mouth
  Surprised,  // taller and rounder: an open "o"
};

struct gridPoint {
  int x;
  int y;
};

// One eyelid: the background-coloured shape that covers part of an eye from its top (TOP)
// or bottom (BOTTOM) edge. Every y is a depth in pixels, measured from that lid's own edge
// into the eye; x is measured from the eye's left side. Drawn as one filled polygon: the
// union of
//   - a band: depth `height` across the whole eye, its inner corners rounded by `radius`
//   - a slant: the triangle (0, y1) (width, y2) (x3, y3), filled from the edge in.
//     y1 = y2 = 0 with the apex at one side gives a slanted lid (angry, sad).
// All zero: no lid.
struct eyelid {
  int y1;
  int y2;
  int x3;
  int y3;
  int height;
  int radius;
};

struct eyes {
  int width;
  int height;
  int radius;
  uint16_t color;
  int distanceCenterX;
  int distanceCenterY;
  int heightOffset;
  int cX;
  int cY;
  bool open;
  bool blinking;
  eyelid lids[2];
};



class Animated_Face {
public:
  Animated_Face(int width, int height);
  Animated_Face();


  //*********************************************************************************************
  //  GENERAL METHODS
  //*********************************************************************************************
  // The face owns no drawing target: size it with begin(), then each frame
  //   1. tick()       advance the animation (rate limited to the frame interval)
  //   2. takeDirty()  which rects changed since the last call (nothing to draw if none)
  //   3. render()     paint the face through a FaceCanvas (see src/canvas/)
  // render() calls canvas.clear() with the background colour first, so it can repaint just
  // the dirty areas (a clipping canvas such as ZGFX's) as well as a whole frame.
  void begin(int width, int height, bool dbug = false);
  bool tick();
  // Fills out[] (room for at least MAX_DIRTY) with the rects that need repainting: where
  // each part of the face was and where it is now. Returns the count; 0 if nothing moved.
  static constexpr uint8_t MAX_DIRTY = 8;
  uint8_t takeDirty(FaceRect *out, uint8_t max = MAX_DIRTY);
  void render(FaceCanvas &c, int originX = 0, int originY = 0);
  uint16_t backgroundColor() const { return _debug ? _FakebgColor : _bgColor; }

  //void setFramerate(uint8_t fps);
  void setAnimiationSpeed(float value);

  //*********************************************************************************************
  //  FACE SETTERS
  //*********************************************************************************************
  void setEyeColor(uint16_t color);
  void setEyeColor(uint16_t l_color, uint16_t r_color);
  void setBGColor(uint16_t color);

  void setCrosshair(bool active);
  //void setSectorLines(bool active);
  //void setFPScounter(bool active);

  void setFaceHorizontalOffset(int16_t offset);
  void setFaceVerticalOffset(int16_t offset);

  void setCuriosity(bool active);
  // How often an idle "look around" actually moves the eyes off-centre, in percent (default 33).
  void setCuriosityMoveChance(uint8_t percent) { _idleMoveChance = percent > 100 ? 100 : percent; }
  void setCuriosity(bool active, int interval, int variation);
  void setCuriosityOffsets(int width_change, int height_change);

  void setPositionDistance(unsigned int distance);
  void setPosition(cardinal_direction direction);

  //*********************************************************************************************
  //  EYE FUNCTIONS
  //*********************************************************************************************
  // Set automated eye blinking, minimal blink interval in full seconds and blink interval variation range in full seconds
  void setAutoblinker(bool active, int interval, int variation);
  void setAutoblinker(bool active);
  // Restart the autoblink and idle-move timers, so each waits a fresh interval before firing.
  void resetTimers();

  void setEyeWidth(int both);
  void setEyeWidth(int leftEye, int rightEye);
  void setEyeHeight(int both);
  void setEyeHeight(int leftEye, int rightEye);
  void setEyeHeightOffset(int leftEye, int rightEye);
  void setEyeBorderradius(int both);
  void setEyeBorderradius(int leftEye, int rightEye);
  void setEyeSpacebetween(int space);
  void setEyeSpacebetween(int leftEye, int rightEye);

  //*********************************************************************************************
  //  MOUTH FUNCTIONS
  //*********************************************************************************************
  void addMouth(bool active);
  void addMouth(bool active, int padding);
  void setMouthCrosshair(bool active);

  void setMouthBorderRadius(int mouth);
  void setMouthWidth(int sizeX);
  void setMouthHeight(int sizeY);
  void setMouthPadding(int padding);
  // How far open the mouth is, 0 (closed line) .. 255 (fully open). Drive it from the audio
  // level while speaking; the face eases toward it. Only affects the neutral mouth shape.
  void setMouthOpen(uint8_t level) { _mouthOpen = level; }
  // RGBroboFace::setEyeExpression() picks one for each expression; call this after it to
  // override that choice.
  void setMouthShape(MouthShape shape) {
    mouth_happy = shape == MouthShape::Smile;
    mouth_sad = shape == MouthShape::Frown;
    mouth_surprised = shape == MouthShape::Surprised;
  }
  MouthShape mouthShape() const {
    return mouth_happy ? MouthShape::Smile : mouth_sad ? MouthShape::Frown : mouth_surprised ? MouthShape::Surprised : MouthShape::Neutral;
  }

private:
  // Interactions (src/interactions/) reach into the face only through the helpers that the
  // InteractionBase class wraps around this access, so the face's public API stays generic.
  friend class InteractionBase;

  //Arduino_GFX *_display;
  //Arduino_GFX *_display;

  void init();


  //*********************************************************************************************
  //  PRE-CALCULATIONS AND ACTUAL DRAWINGS
  //*********************************************************************************************
  // step*(): advance the animation state. Painting is render().
  void stepFace();
  void stepEyes();
  // Spring state of one eased value (see easeTo): float position and velocity, and the int last
  // handed out, to notice when a setter changed the value behind its back.
  struct Ease {
    float x = 0;
    float v = 0;
    int last = 0;
    bool init = false;
  };
  int easeTo(Ease &e, int current, int target, float omega);
  Ease _ease[2][17];  // per eye: width, height, distX, distY, radius, then 6 values for each lid
  Ease _easeSurprise;
  unsigned long _lastStepMs = 0;
  float _stepDt = 20.0f;     // ms since the previous step, clamped to 1..60
  float _stepAlpha = 0.25f;  // 1 - _cur_value^(dt/20): the old per-frame blend, at any dt
  bool _doubleBlink = false;
  // How close to shut counts as shut, so the eye starts to reopen (a spring only approaches it).
  int _blinkShutMargin(int side) const {
    const int m = _eyes[side == LEFT ? LEFT_DEFAULT : RIGHT_DEFAULT].height / 12;
    return m < 3 ? 3 : m;
  }
  void stepMouth();
  
  void renderEyes(FaceCanvas &c, int ox, int oy);
  void renderMouth(FaceCanvas &c, int ox, int oy);
  void renderCrosshairs(FaceCanvas &c, int ox, int oy);
  // fillRoundRect with the shape cleaned up first: nothing if empty, radius clamped to fit.
  static void roundRect(FaceCanvas &c, int x, int y, int w, int h, int radius, uint16_t color);
  // One eyelid (see struct eyelid) as a single polygon; x, y is the eye's top-left on screen.
  void renderLid(FaceCanvas &c, const eyes &e, int side, int x, int y, uint16_t bg);
  FaceRect eyeRect(int side) const;
  FaceRect mouthRect() const;
  // Everything render() reads for one part of the face, to tell whether it changed.
  static constexpr int EYE_SNAP = 24;
  static constexpr int MOUTH_SNAP = 12;
  void snapEye(int side, int *out) const;
  void snapMouth(int *out) const;
  int _snapEye[2][EYE_SNAP];
  int _snapMouth[MOUTH_SNAP];
  FaceRect _snapRect[3];
  bool _snapValid = false;

  void close(bool left, bool right);
  void open(bool left, bool right);
  void blink(bool left, bool right);
  void close() {
    _eyes[LEFT_NEXT].height = 1;   // closing left eye
    _eyes[RIGHT_NEXT].height = 1;  // closing right eye
    _eyes[LEFT].open = false;      // left eye not opened (=closed)
    _eyes[RIGHT].open = false;     // right eye not opened (=closed)
    _eyes[LEFT].blinking = true;
    _eyes[RIGHT].blinking = true;
  }

  // Open both eyes
  void open() {
    _eyes[LEFT].open = true;   // left eye opened - if true, drawEyes() will take care of opening eyes again
    _eyes[RIGHT].open = true;  // right eye opened
    //_eyes[LEFT_NEXT].eyeLidTop = _eyes[LEFT_NEXT].eyeLidBottom = 0;
    //_eyes[RIGHT_NEXT].eyeLidTop = _eyes[RIGHT_NEXT].eyeLidBottom = 0;
  }

  // Trigger eyeblink animation
  void blink() {
    close();
    open();
  }

  // For general setup - screen size and max. frame rate
  int _screenWidth, _prevScreenWidth;    // OLED display width, in pixels
  int _screenHeight, _prevScreenHeight;  // OLED display height, in pixels
  int _frameInterval = 10;               // default value for 50 frames per second (1000/50 = 20 milliseconds)
  unsigned long fpsTimer = 0;            // for timing the frames per second
  uint8_t _framedivisor = 4;

  //FaceSector _sectors[9];

  float _faceCenter_x, _faceCenter_xNext = 0;
  float _faceCenter_y, _faceCenter_yNext = 0;
  uint16_t _eyeColorDefault = WHITE;
  uint16_t _bgColor = BLACK;
  // bool circular_constrain = false;
  // int radius_con;
  uint8_t _padding = 0;

  int16_t _vertical_padding = 0;
  int16_t _horizontal_padding = 0;
  uint16_t _sector_sizeX;
  uint16_t _sector_sizeY;
  float _cur_value = 0.75;
  float _nex_value = 0.25;


  bool cyclops = false;  // if true, draw only one eye
  //bool eyeL_open = false;  // left eye opened or closed?
  //bool eyeR_open = false;  // right eye opened or closed?
  bool idle_center = false;
  bool cross_hair = false;
  bool sector_lines = false;


  //*********************************************************************************************
  //  Eyes Geometry
  //*********************************************************************************************

  //DEFAULTS
  int eyeWidthDefault = 50;
  int eyeHeightDefault = 50;
  int eyeHeightClosedDefault = 1;
  int eyeHeightOffsetDefault = 0;
  int eyeBorderRadiusDefault = 8;
  int spaceBetweenDefault = 5;
  int spaceHeightDefault = 10;

  bool surprise = false;
  int surprisedEyePadding = 0;
  int surprisedEyePaddingNext = 0;  // was uninitialised: heap garbage stretched the eyes (render adds it above and below)

  //*********************************************************************************************
  //  Mouth Geometry
  //*********************************************************************************************

  // Mouth Defaults
  int mouthLx, mouthLx_Next = 0;
  int mouthLy, mouthLy_Next = 0;

  bool mouthActive = false;
  bool mouthCrosshair = false;

  int mouthPaddingDefault = -15;
  int mouthWidthDefault = 50;
  int mouthHeightDefault = 50;
  int mouthRadiusDefault = 25;
  uint16_t _mouthColor = WHITE;

  int mouthWidth, mouthWidthNext;
  int mouthHeight, mouthHeightNext;
  int mouthRadius, mouthRadiusNext;
  int mouthPadding, mouthPaddingNext;

  bool mouth_happy = 0;
  bool mouth_sad = 0;
  bool mouth_surprised = 0;

  int topMouthLip = 0;
  int topMouthLipNext = 0;
  int topMouthRadius = 0;

  int bottomMouthLip = 0;
  int bottomMouthLipNext = 0;

  int surprisedPadding = 0;
  int surprisedPaddingNext = 0;


  //*********************************************************************************************
  //  Macro Animations
  //*********************************************************************************************

  // Animation - horizontal flicker/shiver
  bool hFlicker = 0;
  bool hFlickerAlternate = 0;
  int hFlickerAmplitude = 2;

  // Animation - vertical flicker/shiver
  bool vFlicker = 0;
  bool vFlickerAlternate = 0;
  int vFlickerAmplitude = 10;

  // Animation - auto blinking
  bool autoblinker = 0;            // activate auto blink animation
  int blinkInterval = 1;           // basic interval between each blink in full seconds
  int blinkIntervalVariation = 4;  // interval variaton range in full seconds, random number inside of given range will be add to the basic blinkInterval, set to 0 for no variation
  unsigned long blinktimer = 0;    // for organising eyeblink timing

  // Animation - idle mode: eyes looking in random directions
  bool idle = false;
  uint8_t _idleMoveChance = 33;
  uint8_t _mouthOpen = 0;
  int idleInterval = 1;                  // basic interval between each eye repositioning in full seconds
  int idleIntervalVariation = 3;         // interval variaton range in full seconds, random number inside of given range will be add to the basic idleInterval, set to 0 for no variation
  unsigned long idleAnimationTimer = 0;  // for organising eyeblink timing
  unsigned int idleDistance = 5;
  int idleWidthChange = 0;
  int idleHeightChange = 0;

  // // Animation - eyes confused: eyes shaking left and right
  // bool confused = 0;
  // unsigned long confusedAnimationTimer = 0;
  // int confusedAnimationDuration = 500;
  // bool confusedToggle = 1;

  // // Animation - eyes laughing: eyes shaking up and down
  // bool laugh = 0;
  // unsigned long laughAnimationTimer = 0;
  // int laughAnimationDuration = 500;
  // bool laughToggle = 1;

protected:
  bool setup_complete = false;
  bool _debug = false;
  uint16_t _FakebgColor = RED;
  bool _fps = false;
  uint32_t _lastFps = 0;
  eyes _eyes[6];  //Create default structure for eyes

  void setSurpriseEmotion(bool active) {
    surprise = active;
    if (active)
      surprisedEyePaddingNext = _eyes[LEFT].height / 4;
    else
      surprisedEyePaddingNext = 0;
  }

  // Target shape of one lid (side: TOP or BOTTOM); the face eases toward it. See struct eyelid.
  void set_eye_lid_position(bool eye, bool side, int y1, int y2, int x3, int y3, int height, int radius);
  //void set_mouth_lid_position(int x1, int x2, int height, int radius);

  // // Bottom happy eyelids offset
  // int eyelidsHappyBottomOffsetMax;
  // int eyelidsHappyBottomOffset = 0;
  // int eyelidsHappyBottomOffsetNext = 0;
};
#endif