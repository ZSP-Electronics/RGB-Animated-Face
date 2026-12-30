// FaceMarionette: moods in any mixture instead of one fixed expression, and whole poses the
// way a small model would send them.
//
// Serial Monitor (115200 baud):
//   h a s t   more happy / angry / sad / tired (press again for more, past 1 it is back to 0)
//   n         back to normal
//   m         a pretend model takes over for 5 s, sending 30 poses a second; when it stops,
//             the face goes back to its moods by itself
//
// Needs TFT_eSPI configured for your board (User_Setup.h) and enough RAM for a full-screen
// 16-bit sprite (width * height * 2 bytes; use PSRAM on an ESP32-S3).

#include <TFT_eSPI.h>
#include <RGBRoboFace.h>
#include <interactions/Interactions.h>
#include <marionette/FaceMarionette.h>

TFT_eSPI tft;
TFT_eSprite spr(&tft);
RGBroboFace face;

Interactions<1> interactions(face);
FaceMarionette marionette;

float amount[EMOTIONS_COUNT];
unsigned long modelUntil = 0, lastPose = 0;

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
      case 'm': modelUntil = millis() + 5000; break;
    }
  }
}

// Stands in for a model: looks around in a circle, smiling more on one side.
void runModel() {
  if ((long)(modelUntil - millis()) <= 0 || millis() - lastPose < 33) return;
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
  runModel();
  face.update();
  spr.pushSprite(0, 0);
}
