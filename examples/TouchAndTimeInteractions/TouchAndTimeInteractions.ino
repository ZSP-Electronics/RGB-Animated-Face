// Touch and time interactions: the face reacts to being touched, and to time passing.
//
//   PetToSleep         stroke the screen slowly 3 times: Tired, then asleep
//   HappyOnGentleTap   tap anywhere but the eyes: Happy for a moment
//   LookAtFinger       the eyes follow a finger on the screen
//   TickleToLaugh      4 quick taps: Excited, with a giggle
//   Boredom            no change for a while: Skeptic, then Tired (a touch cheers it up)
//   NightMode          at night (22:00 to 7:00): asleep with dimmed eyes
//   MoodDrift          now and then drifts into a random mood and back
//
// Touch: with a touch panel set up in TFT_eSPI (TOUCH_CS defined, calibrated with
// tft.setTouch()), touch the screen. Without one, use the Serial Monitor (115200 baud):
//   p        a slow stroke across the screen (do it 3 times to pet it to sleep)
//   g        a gentle tap in a corner
//   t        a tickle (4 quick taps)
//   1..9     hold a finger in that part of the screen, laid out like a phone keypad
//            (1 top left, 5 middle, 9 bottom right); 0 lifts it
//   n        switch between day (12:00) and night (23:00)
//
// Boredom is set to 20 s and 20 s here so you can see it; the defaults are 3 and 2 minutes.
// Needs TFT_eSPI configured for your board (User_Setup.h) and enough RAM for a full-screen
// 16-bit sprite (width * height * 2 bytes; use PSRAM on an ESP32-S3).

#include <TFT_eSPI.h>
#include <RGBRoboFace.h>

// The list, then each interaction this sketch uses.
#include <interactions/Interactions.h>
#include <interactions/ex/PetToSleep.h>
#include <interactions/ex/HappyOnGentleTap.h>
#include <interactions/ex/LookAtFinger.h>
#include <interactions/ex/TickleToLaugh.h>
#include <interactions/ex/Boredom.h>
#include <interactions/ex/NightMode.h>
#include <interactions/ex/MoodDrift.h>

TFT_eSPI tft;
TFT_eSprite spr(&tft);
RGBroboFace face;

Interactions<7> interactions(face);  // room for 7

FaceTouch touch;  // the touch input, shared by the touch interactions
int hour = 12;    // the time of day, 0..23 (from an RTC or NTP on a real robot)

PetToSleep pet;
HappyOnGentleTap gentleTap;
LookAtFinger lookAtFinger;
TickleToLaugh tickle;
Boredom boredom;
NightMode night;
MoodDrift drift;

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
  face.setCuriosity(false);        // LookAtFinger and MoodDrift move the eyes instead
  face.setPositionDistance(30);    // how far the eyes move when they look somewhere
  face.setEyeExpression(Normal);

  // Add each interaction, then attach its inputs. They run in this order every frame.
  interactions.add(pet).attach(&touch);
  interactions.add(gentleTap).attach(&touch);
  interactions.add(lookAtFinger).attach(&touch);
  interactions.add(tickle).attach(&touch);
  interactions.add(boredom).attach(&touch);  // a touch cheers it up
  interactions.add(night).attach(&hour);
  interactions.add(drift);                   // no inputs: it only needs time

  // Settings, through each object.
  boredom.setBoredTime(20000);   // bored after 20 s (default 3 min)
  boredom.setTiredTime(20000);   // tired 20 s after that (default 2 min)
  drift.setInterval(15000, 30000);

  Serial.println("Touch & time: p stroke, g tap, t tickle, 1..9 finger / 0 lift, n day/night");
}

// A pretend finger, for the Serial keys.
unsigned long strokeStart = 0;  // a stroke in progress (0: none)
bool fingerHeld = false;
int fingerX = 0, fingerY = 0;

void tapAt(int x, int y) {
  touch.press(x, y);
  touch.release();
}

// The middle of one of 9 areas of the screen, numbered like a phone keypad.
void holdFinger(int key) {
  const int col = (key - 1) % 3, row = (key - 1) / 3;
  fingerX = spr.width() * (2 * col + 1) / 6;
  fingerY = spr.height() * (2 * row + 1) / 6;
  fingerHeld = true;
}

void readSerial() {
  while (Serial.available()) {
    const char c = Serial.read();
    if (c == 'p') strokeStart = millis();
    else if (c == 'g') tapAt(10, spr.height() - 10);
    else if (c == 't')
      for (int i = 0; i < 4; i++) tapAt(spr.width() / 2, spr.height() - 20);
    else if (c >= '1' && c <= '9') holdFinger(c - '0');
    else if (c == '0') fingerHeld = false;
    else if (c == 'n') {
      hour = hour == 12 ? 23 : 12;
      Serial.println(hour == 23 ? "night (23:00)" : "day (12:00)");
    }
  }
}

// Feeds the pretend finger into the FaceTouch. A stroke slides across the lower half of
// the screen over 600 ms.
void pretendTouch() {
  if (strokeStart) {
    const unsigned long t = millis() - strokeStart;
    if (t < 600) {
      touch.press(spr.width() / 5 + (int)(t * spr.width() / 1000), spr.height() * 3 / 4);
      return;
    }
    strokeStart = 0;
    touch.release();
  }
  if (fingerHeld) touch.press(fingerX, fingerY);
  else touch.release();
}

void loop() {
  // Feed the inputs first, in the same task that runs the face (nothing is locked).
#ifdef TOUCH_CS
  uint16_t x, y;
  if (tft.getTouch(&x, &y)) touch.press(x, y);  // the face fills the screen: same coordinates
  else touch.release();
#else
  pretendTouch();
#endif
  readSerial();

  face.update();  // runs the interactions, moves the face, renders into the sprite
  spr.pushSprite(0, 0);
}
