// Sensor interactions: the face reacts to motion (an IMU), sound, light, distance and battery.
//
// Motion (FaceIMU):
//   SurprisedWhenPickedUp  picked up after resting: Surprised
//   WorriedWhenTilted      tipped past 30 degrees: Worried, looking at the low side
//   ScaredWhenFalling      dropped: Surprised and shaking hard
//   SleepWhenFaceDown      laid screen-down for 3 s: asleep; turned over: awake
//   LookWhereTurning       turned left or right: looks that way
// Sound (int levels):
//   TalkingMouth           the mouth moves with the speaker level
//   StartledByLoudNoise    a bang on the microphone: blinks, Surprised
//   WakeOnVoice            a voice while asleep wakes it
// Other sensors (ints):
//   SquintInBrightLight    bright light: squints; dark: Tired
//   NoticeSomeoneClose     someone close: Happy; they leave: looks around for them
//   LowBatteryTired        battery under 20 %: Tired, with dim red eyes
//
// No sensors needed: every reading below is pretend, driven from the Serial Monitor
// (115200 baud). Replace the read...() functions with your own sensors.
//   u        pick it up (a jolt after resting)
//   [ ] \    tilt left / tilt right / level
//   f        drop it (half a second of free fall)
//   v        lay it face down / turn it back over
//   < >      turn it left / right
//   k        talk through the speaker for 2 s (the mouth moves)
//   b        a bang (startles it)
//   w        say something (wakes it if asleep)
//   7 8 9    bright / normal / dark light
//   c        someone comes close / goes away
//   - +      battery down / up by 10 %
//
// Needs TFT_eSPI configured for your board (User_Setup.h) and enough RAM for a full-screen
// 16-bit sprite (width * height * 2 bytes; use PSRAM on an ESP32-S3).

#include <TFT_eSPI.h>
#include <RGBRoboFace.h>

// The list, then each interaction this sketch uses.
#include <interactions/Interactions.h>
#include <interactions/ex/SurprisedWhenPickedUp.h>
#include <interactions/ex/WorriedWhenTilted.h>
#include <interactions/ex/ScaredWhenFalling.h>
#include <interactions/ex/SleepWhenFaceDown.h>
#include <interactions/ex/LookWhereTurning.h>
#include <interactions/ex/TalkingMouth.h>
#include <interactions/ex/StartledByLoudNoise.h>
#include <interactions/ex/WakeOnVoice.h>
#include <interactions/ex/SquintInBrightLight.h>
#include <interactions/ex/NoticeSomeoneClose.h>
#include <interactions/ex/LowBatteryTired.h>

TFT_eSPI tft;
TFT_eSprite spr(&tft);
RGBroboFace face;

Interactions<11> interactions(face);  // room for 11

// The sketch's sensor readings, attached to the interactions by pointer.
FaceIMU imu;
int speakerLevel = 0;  // what the robot is playing, 0..255
int micLevel = 20;     // what it hears, 0..1023
int light = 400;       // a light sensor, 0..1023
int distance = 1000;   // mm to the nearest thing in front
int battery = 80;      // percent

SurprisedWhenPickedUp pickedUp;
WorriedWhenTilted tilted;
ScaredWhenFalling falling;
SleepWhenFaceDown faceDown;
LookWhereTurning turning;
TalkingMouth talking;
StartledByLoudNoise startled;
WakeOnVoice wake;
SquintInBrightLight squint;
NoticeSomeoneClose notice;
LowBatteryTired lowBattery;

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
  face.addMouth(true);             // TalkingMouth needs the mouth
  face.setAutoblinker(true, 2, 4);
  face.setCuriosity(false);        // several of these move the eyes
  face.setPositionDistance(30);    // how far the eyes move when they look somewhere
  face.setEyeExpression(Normal);

  // Add each interaction, then attach its input. They run in this order every frame.
  interactions.add(pickedUp).attach(&imu);
  interactions.add(tilted).attach(&imu);
  interactions.add(falling).attach(&imu);
  interactions.add(faceDown).attach(&imu);
  interactions.add(turning).attach(&imu);
  interactions.add(talking).attach(&speakerLevel);
  interactions.add(startled).attach(&micLevel);
  interactions.add(wake).attach(&micLevel);
  interactions.add(squint).attach(&light);
  interactions.add(notice).attach(&distance);
  interactions.add(lowBattery).attach(&battery);

  // Settings, through each object, matched to these sensors' ranges.
  startled.setJump(250).setMinLevel(300);  // a bang, not a voice
  wake.setThreshold(150);
  notice.setNear(300).setFar(500);         // mm

  Serial.println("Sensors: u [ ] \\ f v < > k b w 7 8 9 c - +  (see the top of the sketch)");
}

// ---- Pretend sensors: replace these with your own readings ---------------------------------

float roll = 0;                    // the tilt [ ] and \ set
bool upsideDown = false;           // v
unsigned long joltUntil = 0;       // u
unsigned long fallUntil = 0;       // f
unsigned long turnUntil = 0;       // < >
float turnRate = 0;
unsigned long talkUntil = 0;       // k
unsigned long bangUntil = 0;       // b
unsigned long voiceUntil = 0;      // w

// True until time t. Each pretend event lasts at least 100 ms, so the face (which reads the
// inputs once a frame) sees it even when loop() runs faster than the frames.
bool before(unsigned long t) { return (long)(t - millis()) > 0; }

// One IMU sample: acceleration in g, rotation in degrees per second, plus the orientation.
// With a real IMU: imu.update(ax, ay, az, gx, gy, gz); imu.setOrientation(roll, pitch, yaw);
void readIMU() {
  float ax = 0, ay = 0, az = upsideDown ? -1 : 1, gy = 0;  // at rest: gravity, 1 g
  if (before(joltUntil)) az += 0.6f;                       // lifted: a jolt upwards
  if (before(fallUntil)) ax = ay = az = 0.05f;          // weightless
  if (before(turnUntil)) gy = turnRate;
  imu.update(ax, ay, az, 0, gy, 0);
  imu.setOrientation(roll, 0, 0);
}

// Sound levels. With a real microphone / speaker, measure them here (e.g. the peak of the
// last few ms of samples).
void readSound() {
  speakerLevel = before(talkUntil) ? (int)(128 + 120 * sin(millis() / 70.0)) : 0;
  if (before(bangUntil)) {
    micLevel = 900;                                        // a short, loud bang
  } else if (before(voiceUntil)) {
    micLevel = micLevel < 220 ? micLevel + 15 : 220;       // a voice builds up
  } else {
    micLevel = 20;                                         // a quiet room
  }
}

void printBattery() {
  Serial.print("battery ");
  Serial.print(battery);
  Serial.println(" %");
}

void readSerial() {
  while (Serial.available()) {
    switch (Serial.read()) {
      case 'u': joltUntil = millis() + 100; break;
      case '[': roll = -40; break;
      case ']': roll = 40; break;
      case '\\': roll = 0; break;
      case 'f': fallUntil = millis() + 500; break;
      case 'v':
        upsideDown = !upsideDown;
        Serial.println(upsideDown ? "face down" : "face up");
        break;
      case '<': turnRate = -120; turnUntil = millis() + 500; break;
      case '>': turnRate = 120; turnUntil = millis() + 500; break;
      case 'k': talkUntil = millis() + 2000; break;
      case 'b': bangUntil = millis() + 100; break;
      case 'w': voiceUntil = millis() + 1000; break;
      case '7': light = 900; break;
      case '8': light = 400; break;
      case '9': light = 50; break;
      case 'c':
        distance = distance > 400 ? 200 : 1000;
        Serial.println(distance < 400 ? "someone close" : "nobody there");
        break;
      case '-': battery = battery >= 10 ? battery - 10 : 0; printBattery(); break;
      case '+': battery = battery <= 90 ? battery + 10 : 100; printBattery(); break;
    }
  }
}

void loop() {
  // Feed the inputs first, in the same task that runs the face (nothing is locked).
  readSerial();
  readIMU();
  readSound();

  face.update();  // runs the interactions, moves the face, renders into the sprite
  spr.pushSprite(0, 0);
}
