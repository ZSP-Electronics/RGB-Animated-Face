#ifndef INTERACTION_BASE_H
#define INTERACTION_BASE_H

// Base class for an interaction: an "if" and an action, run by the face every frame.
//
//   class WakeOnVoice : public InteractionBase {
//   public:
//     WakeOnVoice &attach(const int *level) { _level = level; return *this; }
//   protected:
//     bool check() override { return _level && *_level > 600; }      // the if
//     void perform() override { face().setEyeExpression(Happy); }    // the action
//   private:
//     const int *_level = nullptr;
//   };
//
// Each interaction declares its own attach() taking pointers to the sketch's values it
// needs, and reads them in check(). check() and perform() run inside face.tick(), so they
// may use the face's whole public API (expressions, colours, mouth, blinkEyes(), eyeAt(),
// ...). Keep them short: they run inside the frame.
//
// RTOS: the face runs the interactions holding its list's lock. Write the attached values
// from the task that calls face.tick(), or from another task inside interactions.write()
// (see Interactions.h), never from an interrupt.

#include "../RGBRoboFace.h"
#include "FaceLock.h"
#include <math.h>

// A touch, in face coordinates: (0, 0) is the top-left of the area the face renders into.
// Call press() on each reading while the finger is down and release() when it lifts.
// `presses` counts every press, so an interaction notices a tap even if the finger went
// down and up again between two frames.
struct FaceTouch
{
  int16_t x = 0;
  int16_t y = 0;
  bool pressed = false;
  uint16_t presses = 0;

  void press(int px, int py)
  {
    if (!pressed)
      presses++; // a new press
    pressed = true;
    x = (int16_t)px;
    y = (int16_t)py;
  }
  void release() { pressed = false; } // x, y stay where the finger lifted
};

// An IMU reading. Call update() with each new sample from the sensor, and
// setOrientation() / setHeading() if your IMU library works those out (sensor fusion, a
// magnetometer); an interaction reads the fields. Axes are the sensor's own, so map them to
// the robot first if they differ: x to the face's right, y up, z out of the screen.
//   ax, ay, az   acceleration in g (1 g = 9.81 m/s²; lying still: about 1 g total, gravity)
//   gx, gy, gz   rotation rate in degrees per second
//   roll         tilt to the side, in degrees (positive: right side down)
//   pitch        tilt forward / back, in degrees (positive: nose up)
//   yaw          turn left / right, in degrees, from wherever the IMU started (it drifts)
//   heading      compass bearing, 0..360 degrees from magnetic north (needs a magnetometer)
// `samples` counts every update(), so an interaction can tell a new reading from an old one.
// The orientation setters do not count: call them alongside update().
struct FaceIMU
{
  float ax = 0, ay = 0, az = 0;
  float gx = 0, gy = 0, gz = 0;
  float roll = 0, pitch = 0, yaw = 0;
  float heading = 0;
  uint16_t samples = 0;

  void setOrientation(float rollDeg, float pitchDeg, float yawDeg)
  {
    roll = rollDeg;
    pitch = pitchDeg;
    yaw = yawDeg;
  }
  // Wrapped into 0..360.
  void setHeading(float deg)
  {
    deg = fmodf(deg, 360.0f);
    heading = deg < 0 ? deg + 360.0f : deg;
  }

  void update(float accX, float accY, float accZ, float gyroX, float gyroY, float gyroZ)
  {
    ax = accX;
    ay = accY;
    az = accZ;
    gx = gyroX;
    gy = gyroY;
    gz = gyroZ;
    samples++;
  }

  // Total acceleration, in g: about 1 at rest, more when shaken or bumped, near 0 in a fall.
  float accel() const { return sqrtf(ax * ax + ay * ay + az * az); }
  // Total rotation rate, in degrees per second: near 0 when not turning.
  float rotation() const { return sqrtf(gx * gx + gy * gy + gz * gz); }
};

//*********************************************************************************************
//  INTERACTION BASE
//*********************************************************************************************
template <uint8_t N>
class Interactions;

class InteractionBase
{
public:
  InteractionBase() {}
  virtual ~InteractionBase() {}
  InteractionBase(const InteractionBase &) = delete;
  InteractionBase &operator=(const InteractionBase &) = delete;

  // isEnabled(true / false) switches an interaction on or off in one line. Off, it stays in
  // the list with its inputs but is skipped. Safe from any task: once added, it takes the
  // list's lock.
  //   eyeTouch.isEnabled(false);                                  // while running
  //   interactions.add(eyeTouch).attach(&touch).isEnabled(false); // added, but starts off
  InteractionBase &isEnabled(bool on)
  {
    if (_lock)
    {
      FaceLockGuard g(*_lock);
      _enabled = on;
    }
    else
      _enabled = on;
    return *this;
  }
  bool isEnabled() const // no argument: is it on?
  {
    if (!_lock)
      return _enabled;
    FaceLockGuard g(*_lock);
    return _enabled;
  }

  // In an Interactions list (add() succeeded).
  bool added() const { return _added; }

protected:
  virtual bool check() = 0; // true: run perform() this frame
  virtual void perform() = 0;

  // Only valid inside check() / perform().
  RGBroboFace &face() { return *_face; }
  unsigned long now() const { return _now; } // millis() of this frame

private:
  template <uint8_t N>
  friend class Interactions;
  bool _added = false;
  RGBroboFace *_face = nullptr;
  FaceMutex *_lock = nullptr; // the list's, once added
  bool _enabled = true;
  unsigned long _now = 0;
};

#endif
