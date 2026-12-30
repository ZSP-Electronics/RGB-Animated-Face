// FaceMarionette: moods in any mixture instead of one fixed expression, and whole poses the
// way a small model would send them.
//
// Serial Monitor (115200 baud):
//   h a s t   more happy / angry / sad / tired (press again for more, past 1 it is back to 0)
//   n         back to normal
//   p         a pretend touch for 2 s
//   o         switch the trained model on or off (see below)
//   m         something else takes over for 5 s, sending 30 poses a second; when it stops, the
//             face goes back to its moods by itself
//
// Trained model: copy the face_model.h that tools/face-model/train.py writes into this
// sketch's folder and it is used. Without it, the face runs on the hand-made moods.
//
// The face takes the colour of its moods. Your own colours: copy the face_colors.h that the
// pose tool saves into this sketch's folder.
//
// Needs TFT_eSPI configured for your board (User_Setup.h) and enough RAM for a full-screen
// 16-bit sprite (width * height * 2 bytes; use PSRAM on an ESP32-S3).

#include <TFT_eSPI.h>
#include <RGBRoboFace.h>
#include <interactions/Interactions.h>
#include <marionette/FaceMarionette.h>
#if __has_include("face_model.h")
  #include "face_model.h"
  const FaceModel *trained = &faceModel;
#else
  const FaceModel *trained = nullptr;
#endif

#if __has_include("face_colors.h")
  #include "face_colors.h"
#else
void applyFaceColors(FaceMarionette &m) { m.useMoodColors(); }  // the built-in ones
#endif

TFT_eSPI tft;
TFT_eSprite spr(&tft);
RGBroboFace face;

Interactions<1> interactions(face);
FaceMarionette marionette;

float amount[EMOTIONS_COUNT];
unsigned long posesUntil = 0, lastPose = 0;
unsigned long touchedAt = 0;
bool everTouched = false, modelOn = true;

void setup() {
  Serial.begin(115200);
  tft.init();
  tft.setRotation(1);
  spr.setColorDepth(16);
  if (!spr.createSprite(tft.width(), tft.height()))
    while (true) delay(1000);  // not enough memory for the sprite

  face.begin(&spr);
  face.addMouth(true, 20);
  face.setAutoblinker(true, 2, 4);

  FaceSize size;
  size.eyeWidth = 80;
  size.eyeHeight = 90;
  size.eyeRadius = 24;
  size.eyeSpacing = 24;
  size.mouthWidth = 90;
  size.mouthHeight = 40;
  interactions.add(marionette).setSize(size);
  applyFaceColors(marionette);
  if (!marionette.setModel(trained)) Serial.println("face_model.h does not fit this version");
}

void more(eEmotions e) {
  amount[e] = amount[e] > 0.95f ? 0 : amount[e] + 0.25f;
  marionette.setMood(e, amount[e]);
}

void readSerial() {
  while (Serial.available()) {
    switch (Serial.read()) {
      case 'h': more(Happy); break;
      case 'a': more(Angry); break;
      case 's': more(Sad); break;
      case 't': more(Tired); break;
      case 'n':
        for (float &a : amount) a = 0;
        marionette.clearMoods();
        break;
      case 'p':
        touchedAt = millis();
        everTouched = true;
        break;
      case 'o':
        modelOn = !modelOn;
        marionette.setModel(modelOn ? trained : nullptr);
        Serial.println(!trained ? "no face_model.h" : modelOn ? "model on" : "model off");
        break;
      case 'm': posesUntil = millis() + 5000; break;
    }
  }
}

// What the robot senses. This sketch only has a pretend touch in the middle of the screen;
// fill in what your robot has, on the scales in FaceModel.h.
void senseWorld() {
  FaceInputs in;
  if (everTouched) {
    const unsigned long ago = millis() - touchedAt;
    in.touched = ago < 2000 ? 1 : 0;
    in.touchRecent = ago < 2000 ? 1 : ago < 7000 ? 1 - (ago - 2000) / 5000.0f : 0;
    if (ago > 7000) everTouched = false;
  }
  marionette.setInputs(in);
}

// Whole poses from outside: looks around in a circle, smiling more on one side.
void sendPoses() {
  if ((long)(posesUntil - millis()) <= 0 || millis() - lastPose < 33) return;
  lastPose = millis();
  const float a = millis() * 0.002f;
  FacePose pose;
  pose.gazeX = cosf(a);
  pose.gazeY = sinf(a);
  pose.mouthCurve = cosf(a);
  marionette.setPose(pose);
}

void loop() {
  readSerial();
  senseWorld();
  sendPoses();
  face.update();
  spr.pushSprite(0, 0);
}
