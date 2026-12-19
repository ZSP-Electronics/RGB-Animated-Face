// Interactions with FreeRTOS tasks (ESP32): the inputs are written by their own tasks, on
// either core, and the face runs in loop(). The Interactions list's lock keeps every update
// whole: write() holds it while a task writes, and the face holds it while it runs.
//
//   imuTask     reads the IMU (pretend here) and writes the FaceIMU         -> DizzyAfterShaking
//   touchTask   reads the touch panel (or the Serial Monitor) -> FaceTouch  -> EyeTouchBlink
//   moodTask    changes the face's expression every few seconds             -> EmotionColor fades
//
// Serial Monitor (115200 baud), without a touch panel:
//   l / r   tap the left / right eye
//   d       shake the robot for 1.5 s (it gets dizzy)
//
// Needs an ESP32, TFT_eSPI configured for your board (User_Setup.h) and enough RAM for a
// full-screen 16-bit sprite (use PSRAM on an ESP32-S3).

#ifndef ESP32
#error "This example uses FreeRTOS tasks: build it for an ESP32"
#endif

#include <TFT_eSPI.h>
#include <RGBRoboFace.h>
#include <interactions/Interactions.h>
#include <interactions/ex/EyeTouchBlink.h>
#include <interactions/ex/DizzyAfterShaking.h>
#include <interactions/ex/EmotionColor.h>

TFT_eSPI tft;
TFT_eSprite spr(&tft);
RGBroboFace face;

Interactions<3> interactions(face);

FaceTouch touch;  // written by touchTask
FaceIMU imu;      // written by imuTask

EyeTouchBlink eyeTouch;
DizzyAfterShaking dizzy;
EmotionColor emotionColor;

volatile unsigned long shakeUntil = 0;  // set by the 'd' key, read by imuTask

// ---- Tasks -----------------------------------------------------------------------------------

// Reads the IMU every 10 ms. Replace the pretend sample with your IMU library's reading.
void imuTask(void *) {
  for (;;) {
    float ax = 0;
    if ((long)(shakeUntil - millis()) > 0) ax = (millis() / 60) % 2 ? 2.5f : -2.5f;  // shaking
    interactions.write([&] { imu.update(ax, 0, 1, 0, 0, 0); });  // one whole sample at a time
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// Reads the touch panel (if there is one) and the Serial Monitor keys every 10 ms.
void touchTask(void *) {
  for (;;) {
#ifdef TOUCH_CS
    interactions.write([&] {  // getTouch() inside too: it shares the SPI bus with the display
      uint16_t x, y;
      if (tft.getTouch(&x, &y)) touch.press(x, y);
      else touch.release();
    });
#endif
    while (Serial.available()) {
      const char c = Serial.read();
      if (c == 'l' || c == 'r') {
        const int side = c == 'l' ? LEFT : RIGHT;
        interactions.write([&] {  // eyeBounds() reads the face: inside the lock too
          const FaceRect e = face.eyeBounds(side);
          touch.press(e.x + e.w / 2, e.y + e.h / 2);
          touch.release();
        });
      }
      if (c == 'd') shakeUntil = millis() + 1500;
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// Changes the expression every 4 s, from another task: safe because loop() runs the face
// inside the same lock.
void moodTask(void *) {
  static const eEmotions moods[] = {Normal, Happy, Excited, Sad, Worried, Angry};
  for (int i = 0;; i = (i + 1) % 6) {
    vTaskDelay(pdMS_TO_TICKS(4000));
    interactions.write([&] { face.setEyeExpression(moods[i]); });
  }
}

// ---- Setup and the face's own task (loop) ----------------------------------------------------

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

  interactions.add(eyeTouch).attach(&touch);
  interactions.add(dizzy).attach(&imu);
  interactions.add(emotionColor);

  // The input tasks, on the other core from loop() (core 1 on most ESP32 boards).
  xTaskCreatePinnedToCore(imuTask, "imu", 4096, nullptr, 2, nullptr, 0);
  xTaskCreatePinnedToCore(touchTask, "touch", 4096, nullptr, 2, nullptr, 0);
  xTaskCreatePinnedToCore(moodTask, "mood", 4096, nullptr, 1, nullptr, 0);

  Serial.println("RTOS interactions: l / r tap an eye, d shake");
}

void loop() {
  // The face, and pushing it to the panel, inside the lock: then no task can change the face
  // or its inputs halfway through a frame. A touch panel on the same SPI bus is also only
  // read while the display is not using it, since getTouch() runs inside write() too.
  interactions.write([&] {
    face.update();
    spr.pushSprite(0, 0);
  });
  delay(1);  // let the other tasks in
}
