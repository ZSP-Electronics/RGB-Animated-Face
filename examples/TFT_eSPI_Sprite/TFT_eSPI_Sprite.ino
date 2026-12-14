// The face on a TFT_eSPI display through a full-screen 16-bit sprite.
// Needs TFT_eSPI configured for your board (User_Setup.h) and enough RAM for the sprite
// (width * height * 2 bytes; use PSRAM on an ESP32-S3).
#include <TFT_eSPI.h>
#include <RGBRoboFace.h>

TFT_eSPI tft;
TFT_eSprite spr(&tft);
RGBroboFace face;

void setup()
{
  tft.init();
  tft.setRotation(1);
  spr.setColorDepth(16);
  if (!spr.createSprite(tft.width(), tft.height()))
    while (true) delay(1000); // not enough memory for the sprite

  face.begin(&spr);
  face.setEyeWidth(80);
  face.setEyeHeight(90);
  face.setEyeBorderradius(24);
  face.setEyeSpacebetween(24);
  face.addMouth(true);
  face.setAutoblinker(true, 2, 4);
  face.setCuriosity(true);
  face.setEyeExpression(Normal);
}

void loop()
{
  // Change expression every few seconds, to show them off.
  static uint32_t next = 0;
  static int e = 0;
  if (millis() > next)
  {
    face.setEyeExpression((eEmotions)e);
    e = (e + 1) % EMOTIONS_COUNT;
    next = millis() + 3000;
  }

  face.update();          // renders into the sprite when something moved
  spr.pushSprite(0, 0);
}
