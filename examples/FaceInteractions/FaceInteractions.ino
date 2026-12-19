// Interactions: behaviours the face runs by itself every frame, each an "if" and an action.
//
// This sketch uses the library's example interactions and one written right here:
//   EyeTouchBlink         touch an eye and it blinks
//   AngerAfterEyeTouch    poke the eyes 3 times and it gets angry and shakes
//   SadnessAfterEyeTouch  poke the eyes 10 times and it cries (added, but starts switched off)
//   EmotionColor          the eye colour follows the expression
//   DizzyAfterShaking     shake the robot for a second and it wobbles, confused (IMU)
//   SleepWhenIdle         falls asleep after 30 s without a touch, wakes on the next
//                         (SleepWhenIdle.h, in this sketch's folder)
//
// Touch: with a touch panel set up in TFT_eSPI (TOUCH_CS defined, calibrated with
// tft.setTouch()), touch the screen. Without one, use the Serial Monitor (115200 baud):
//   l / r   tap the left / right eye
//   e       next expression (watch the eye colour fade)
//   a / s   switch the anger / sadness interaction on or off
//   d       shake the robot for 1.5 s (a pretend IMU)
//
// IMU: readIMU() below pretends; replace its body with your IMU library's readings.
//
// Needs TFT_eSPI configured for your board (User_Setup.h) and enough RAM for a full-screen
// 16-bit sprite (width * height * 2 bytes; use PSRAM on an ESP32-S3).

#include <TFT_eSPI.h>
#include <RGBRoboFace.h>

// The list, then each interaction this sketch uses.
#include <interactions/Interactions.h>
#include <interactions/ex/EyeTouchBlink.h>
#include <interactions/ex/AngerAfterEyeTouch.h>
#include <interactions/ex/SadnessAfterEyeTouch.h>
#include <interactions/ex/EmotionColor.h>
#include <interactions/ex/DizzyAfterShaking.h>

// An interaction of your own, in this sketch's folder.
#include "SleepWhenIdle.h"

TFT_eSPI tft;
TFT_eSprite spr(&tft);
RGBroboFace face;

Interactions<6> interactions(face);  // room for 6

FaceTouch touch;  // the sketch's touch input, shared by the touch interactions
FaceIMU imu;      // the sketch's IMU input

EyeTouchBlink eyeTouch;
AngerAfterEyeTouch anger;          // angry on the 3rd eye touch (the default)
SadnessAfterEyeTouch sadness;      // cries on the 3rd eye touch, until setup() changes it
EmotionColor emotionColor;
SleepWhenIdle sleepWhenIdle;
DizzyAfterShaking dizzy;

void setup() {
  Serial.begin(115200);

  tft.init();
  tft.setRotation(1);
  spr.setColorDepth(16);
  if (!spr.createSprite(tft.width(), tft.height()))
    while (true) delay(1000);  // not enough memory for the sprite

  face.begin(&spr);
  face.setEyeWidth(80);
  face.setEyeHeight(90);
  face.setEyeBorderradius(24);
  face.setEyeSpacebetween(24);
  face.addMouth(true);
  face.setAutoblinker(true, 2, 4);
  face.setCuriosity(true);
  face.setEyeExpression(Normal);

  // Add each interaction, then attach its inputs. They run in this order every frame.
  interactions.add(eyeTouch).attach(&touch);
  interactions.add(anger).attach(&touch).setAngryTime(3000);
  interactions.add(sadness).attach(&touch).isEnabled(false);  // set up, but off for now
  interactions.add(emotionColor);                             // no inputs: it watches the face
  interactions.add(sleepWhenIdle).attach(&touch).setIdleTime(30000);
  interactions.add(dizzy).attach(&imu);                       // confused after 1 s of shaking

  // Settings can also be changed on their own, through the object, at any time (here, or
  // later in loop()). Sadness defaults to 3 touches; now it takes 10 to cry.
  sadness.setTouches(10);

  Serial.println("Interactions: l/r tap an eye, e next expression, a/s toggle anger/sadness, "
                 "d shake");
}

// Taps the middle of an eye, as a touch panel would.
void tapEye(int side) {
  const FaceRect r = face.eyeBounds(side);
  touch.press(r.x + r.w / 2, r.y + r.h / 2);
  touch.release();
}

// Fills the FaceIMU with one sample. This one pretends: at rest it reads gravity (1 g on z),
// and after 'd' it swings hard side to side. With a real IMU, read it here instead:
//   imu.update(ax, ay, az, gx, gy, gz);        // g and degrees per second
//   imu.setOrientation(roll, pitch, yaw);      // if your library works these out
unsigned long shakeUntil = 0;

void readIMU() {
  if ((long)(shakeUntil - millis()) > 0) {
    const float side = (millis() / 60) % 2 ? 2.5f : -2.5f;  // left, right, left...
    imu.update(side, 0, 1, 0, 0, 0);
  } else {
    imu.update(0, 0, 1, 0, 0, 0);
  }
}

void readSerial() {
  while (Serial.available()) {
    switch (Serial.read()) {
      case 'l': tapEye(LEFT); break;
      case 'r': tapEye(RIGHT); break;
      case 'e': face.setEyeExpression((eEmotions)((face.expression() + 1) % EMOTIONS_COUNT)); break;
      case 'a':
        anger.isEnabled(!anger.isEnabled());
        Serial.println(anger.isEnabled() ? "anger on" : "anger off");
        break;
      case 's':
        sadness.isEnabled(!sadness.isEnabled());
        Serial.println(sadness.isEnabled() ? "sadness on" : "sadness off");
        break;
      case 'd': shakeUntil = millis() + 1500; break;
    }
  }
}

void loop() {
  // Feed the inputs first, in the same task that runs the face (nothing is locked).
#ifdef TOUCH_CS
  uint16_t x, y;
  if (tft.getTouch(&x, &y)) touch.press(x, y);  // the face fills the screen: same coordinates
  else touch.release();
#endif
  readSerial();
  readIMU();

  face.update();  // runs the interactions, moves the face, renders into the sprite
  spr.pushSprite(0, 0);
}
