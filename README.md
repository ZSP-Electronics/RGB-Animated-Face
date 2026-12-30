# RGB-Animated-Face

An animated robot face for RGB565 screens: two eyes with lids, an optional mouth,
15 expressions, blinking and looking around, all with eased motion.

![screenshot](assets/face_image.jpg)

The face depends on no graphics library. It draws through a small `FaceCanvas` interface,
and adapters connect that to TFT_eSPI, Adafruit_GFX, Arduino_GFX, LovyanGFX or
[ZGFX](https://github.com/ZSP-Electronics/ZGFX). It reports which parts moved, so only those
need repainting. Version 2.0 required ZGFX and is kept at the `v2.0.0` tag; version 0.1 drew
through Arduino_GFX and is kept at the `v0.1` tag.

## Expressions

`setEyeExpression()` sets one of 15 expressions (`eEmotions`); the face eases into it.

![eye expressions](assets/eye_expressions.png)

With `addMouth(true)`, each expression also sets a mouth (`MouthShape`): Smile for Happy and
Excited, Surprised for Surprised, Frown for Annoyed, Angry, Furious, Disgust, Sad and
Worried, and Neutral for the rest. Call `setMouthShape()` after `setEyeExpression()` to pick a different
one. The Neutral mouth also opens with `setMouthOpen(0..255)` (for example from an audio
level while speaking), shown in the last four panels.

![eye and mouth expressions](assets/face_expressions.png)

### Between the expressions

For anything the 15 expressions do not cover, set the lids and the mouth yourself. The face
eases toward the values, so they can change every frame:

```cpp
face.setEyelid(LEFT, TOP, 0.1f, 0.4f);           // a little angry: outer, inner corner depth
face.setEyelid(RIGHT, TOP, 0.1f, 0.4f);          // the same numbers mirror on the other eye
face.setEyelid(LEFT, BOTTOM, 0, 0, 0.2f, 1.0f);  // raised, rounded lower lid: cover, rounding
face.setMouthCurve(0.3f);                        // -1 frown .. 0 straight .. 1 smile
face.setMouthOpen(120);                          // opens at any curve
```

Depths are fractions of the eye's open height, so set its size first. `setEyeExpression()`
replaces all of these, and `setMouthShape()` replaces the curve.

### Moods in any mixture, or a model

`FaceMarionette` drives all of that for you, every frame. Give it moods, or whole poses from
a small model:

```cpp
#include <interactions/Interactions.h>
#include <marionette/FaceMarionette.h>

Interactions<1> interactions(face);
FaceMarionette marionette;

FaceSize size;                                  // what 1.0 means, in pixels
size.eyeWidth = 80; size.eyeHeight = 90;
interactions.add(marionette).setSize(size);     // add it last

marionette.setMood(Happy, 0.7f);                // moods mix and ease over setMoodTime()
marionette.setMood(Tired, 0.3f);
marionette.lookAt(-0.5f, 0.2f);                 // left, a little up
marionette.setSpeech(level);                    // 0..1, opens the mouth in any mood

FacePose pose;                                  // or: 28 numbers from a model, ~30 a second
for (int i = 0; i < FacePose::COUNT; i++) pose.set(i, output[i]);
marionette.setPose(pose);                       // false, and ignored, if one is NaN
```

A small model can also learn your taste from examples. Make them in a browser with
`tools/face-model/pose_tool.html`, train with one command, and pass the result to
`setModel()`; [tools/face-model](tools/face-model/README.md) has the steps.

`marionette.useMoodColors()` colours the eyes and mouth by mood, mixing the colours as the
moods mix; `setMoodColor(Happy, RGB565(255, 216, 61))` changes one. Leave out `EmotionColor`
then.

When poses stop coming for `setPoseTimeout()` (500 ms), the face goes back to its moods.
`moodPose(Happy)` is the hand-made pose behind a mood, to change to taste. The marionette
sets the eyes' size, lids and spacing, the face's offset and the mouth itself, so leave out
interactions that set expressions; blinks, shakes and tears still work. See
`examples/FaceMarionette`.

### Shaking and tears

`face.shake(ms, px)` shakes the whole face side to side, dying away over `ms` (sharp, not
eased; `shaking()` while it lasts). `face.setTears(true)` makes drops fall from under each eye
until `setTears(false)`; `setTearColor()` changes their colour (light blue by default).

### Colours

`setEyeColor()`, `setMouthColor()` and `setBGColor()` fade from the current colour to the new
one over `setColorFadeTime(ms)` (300 ms by default, 0 for instant); colours set before the
first `tick()` apply at once. Inside the face, `get_color_gradient(from, to, t)` blends two
RGB565 colours channel by channel with `lerp(a, b, t)`.

**Gradient eyes.** `setEyeColor()` also takes a `FaceGradient`, for both eyes or one each:

```cpp
face.setEyeColor(FaceGradient::vertical(CYAN, BLUE));        // top to bottom
face.setEyeColor(FaceGradient::horizontal(RED, YELLOW));     // left to right
face.setEyeColor(FaceGradient::radial(WHITE, CYAN),          // centre to edge, left eye
                 FaceGradient::radial(WHITE, MAGENTA));      // right eye
face.setEyeColor(WHITE);                                     // back to solid (fades out)
```

The gradient is fitted to each eye's full open size, so it stays still while the eye blinks.
Its colours fade like any colour change (a change of direction is instant), and `eyeColor(side)`
returns the current one. Drawing a gradient needs a canvas that can: `ZgfxCanvas` does, with
**ZGFX 2.1.0 or later**. Other adapters (`GfxCanvas`) fill the eye with the colour halfway
between the two, so the same sketch still runs on them.

## Install (PlatformIO)

```ini
lib_deps =
    https://github.com/ZSP-Electronics/RGB-Animated-Face.git#v2.2.0
```

Add the graphics library your display uses next to it; the face needs nothing else. Pin a
tag rather than tracking `main`, so a project keeps building with the version it was tested
against; update by changing the tag.

While changing the library itself, point a project at your local checkout instead, so edits
show up without a release:

```ini
lib_deps =
    symlink://C:/path/to/RGB-Animated-Face
```

## How the library is laid out

| File | What it does |
| --- | --- |
| `src/Animated_Face.h/.cpp` | Base class. Builds the face (eyes, eyelids, optional mouth), its colours and position, and animates it: eased motion, blinking (auto-blinker), looking around (curiosity), and rendering through a `FaceCanvas` with dirty rectangles. Runs the interactions once per frame from `tick()`. Knows nothing about emotions, input or graphics libraries. |
| `src/RGBRoboFace.h/.cpp` | `RGBroboFace`, derived from `Animated_Face`. Defines the emotions (`eEmotions`) and the eyelid shapes for each one (`setEyeExpression()`), plus the optional TFT_eSPI sprite target. This is the class a sketch uses. |
| `src/canvas/` | `FaceCanvas`, the interface the face draws through, and header-only adapters for real targets; see [Drawing](#drawing). |
| `src/interactions/` | Optional behaviours the face runs every frame: an `if` and an action each, fed by pointers to the sketch's values; see [Interactions](#interactions). |
| `src/marionette/` | Optional, header-only. `FacePose`, a whole face as 28 numbers, and `FaceMarionette`, which drives the face from moods, optionally corrected by a trained `FaceModel`. |
| `tools/face-model/` | The pose tool and the training script for `FaceModel`. Not part of the build. |

## Drawing

The face owns no drawing target. Size it with `begin(width, height)`, then each frame call
`tick()` to advance the animation, `takeDirty()` to get the rectangles that changed (none
means nothing to draw), and `render(canvas)` to paint. `render()` takes a `FaceCanvas`: wrap
your display in one of the adapters in `src/canvas/`. They are header-only and included by
your sketch, so the library pulls in no graphics library of its own.

**Any Adafruit_GFX-style library** (TFT_eSPI, TFT_eSprite, Adafruit_GFX, Arduino_GFX,
LovyanGFX) with `GfxCanvas<T>`. `clear()` fills the whole display unless you `setArea()`:

```cpp
#include <RGBRoboFace.h>
#include <canvas/GfxCanvas.h>

Adafruit_ST7789 tft(...);
GfxCanvas<Adafruit_ST7789> canvas(tft);
RGBroboFace face;

void setup() { /* tft.init(...) */ face.begin(tft.width(), tft.height()); }
void loop() {
  face.tick();
  FaceRect dirty[Animated_Face::MAX_DIRTY];
  if (face.takeDirty(dirty)) face.render(canvas);
}
```

Drawing straight to a panel this way can flicker; drawing into an off-screen canvas
(`GFXcanvas16`, a TFT_eSprite) and pushing it avoids that.

**TFT_eSPI sprite** shortcut. Compiled when TFT_eSPI is in the project: `begin(&sprite)`,
then `update()` every loop and push the sprite as usual. `update()` redraws only when
something moved. See `examples/TFT_eSPI_Sprite`.

```cpp
RGBroboFace face;
face.begin(&spr);   // a 16-bit sprite
// each loop:
face.update();
spr.pushSprite(0, 0);
```

**ZGFX** (2.1 or later) with `ZgfxCanvas`. It honours the `zgfx::Canvas` clip, so a `zgfx::Screen` can
repaint only the dirty areas; `toZgfx()` converts a `FaceRect` for `invalidate()`. To put the
face on a `zgfx::Screen`, wrap it in a small `zgfx::Widget`. `examples/ZGFX_Screen` is a complete
sketch: the face as a widget (`FaceWidget.h`) with gradient eyes, a label and two buttons on a
`zgfx::Screen`, drawn into a PSRAM frame buffer and copied to the panel with TFT_eSPI, only the
areas that changed. ZGFX isn't a dependency of this library, so install it alongside for that
sketch.

**Another target**: derive from `FaceCanvas` and implement `clear`, `fillRoundRect` and
`drawLine` (RGB565 colours). `fillPolygon`, used for the eyelids, has a built-in scanline
fill; override it if your library has its own (`ZgfxCanvas` uses ZGFX's). Override
`fillRoundRectGradient` too if it can fill gradients (otherwise gradient eyes are one colour). The face hands
over only valid shapes, with the corner radius already clamped.

## Interactions

An interaction is an `if` and an action that the face checks every frame: "if an eye was
touched, blink it". Interactions are optional and kept out of the face classes, so each
robot picks its own. The library ships some in `src/interactions/ex/`, and a sketch can add
its own the same way.

A sketch sets up three things: the list (`Interactions<N>`, with room for N), an `#include`
for each interaction it wants, and an object for each. Four example
sketches show them in use, each driven by real hardware or, without it, from the Serial
Monitor:

- `examples/FaceInteractions`: the eye-touch ones, `EmotionColor`, `DizzyAfterShaking`, and one
  written in the sketch (`SleepWhenIdle.h`).
- `examples/TouchAndTimeInteractions`: `PetToSleep`, `HappyOnGentleTap`, `LookAtFinger`,
  `TickleToLaugh`, `Boredom`, `NightMode` and `MoodDrift`.
- `examples/SensorInteractions`: the IMU, sound, light, distance and battery ones, with
  pretend sensors to replace with your own.
- `examples/RTOS_Interactions` (ESP32): inputs written by their own FreeRTOS tasks through
  `write()`, and the face run inside the lock so another task can change its expression.

```cpp
#include <RGBRoboFace.h>
#include <interactions/Interactions.h>
#include <interactions/ex/EyeTouchBlink.h>   // each interaction you want
#include <interactions/ex/EmotionColor.h>

RGBroboFace face;
Interactions<2> interactions(face);   // room for 2, fixed here (no heap)

FaceTouch touch;                       // the sketch's values, attached by pointer
EyeTouchBlink eyeTouch;                // one object for each interaction
EmotionColor emotionColor;

void setup() {
  // ... face.begin(...) ...
  interactions.add(eyeTouch).attach(&touch);   // add, then attach its inputs
  interactions.add(emotionColor);              // this one needs no inputs
}

void loop() {
  // coordinates relative to the face:
  if (panelTouched) touch.press(x, y); else touch.release();
  face.tick();                                 // runs the interactions, then animates
}
```

Each frame, before the face moves, `tick()` runs `if (check()) perform();` for every enabled
interaction, in the order they were added. Interactions are added once, in `setup()`, and
stay: there is no remove, switch one off instead. `add()` does nothing when the list is full
(check `added()`). Make the interactions globals, like the list, so they outlive it.

**Switching one off** is one line, and its logic stays in place:

```cpp
eyeTouch.isEnabled(false);                                    // off from the next frame
eyeTouch.isEnabled(true);                                     // back on
interactions.add(eyeTouch).attach(&touch).isEnabled(false);   // set up, but starts off
```

A disabled interaction stays in the list (keeping its place and its inputs) but is not
checked. `isEnabled()` with no argument says whether it is on.

**Inputs are plain pointers.** `attach()` takes pointers to the sketch's own variables, and
the interaction reads them each frame. In a simple sketch that reads its sensors in `loop()`
and calls `face.tick()` there too, that's all.

**Safe with an RTOS.** Each `Interactions` list has a lock (`FaceLock.h`: a FreeRTOS
recursive mutex on ESP32, nothing on boards without an RTOS). The face holds it while it runs
the interactions. Another task that writes their inputs does it inside `write()`, which holds
the same lock, so an interaction never sees half of an update (an x from one touch and a y
from the next):

```cpp
void touchTask(void *) {                       // a FreeRTOS task reading the touch panel
  for (;;) {
    uint16_t x, y;
    if (readPanel(&x, &y)) interactions.write([&] { touch.press(x, y); });
    else                   interactions.write([&] { touch.release(); });
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}
```

`add()` and `isEnabled()` take the lock themselves, so they are safe from any task. Settings
(`setTouches()`, ...) can go inside `write()` too, and `lock()` / `unlock()` hold it by hand.

The face itself is only covered if it runs inside the lock as well. Do that, and any task can
change it through `write()`:

```cpp
void loop() { interactions.write([&] { face.update(); }); }          // the face's task
interactions.write([&] { face.setEyeExpression(Happy); });           // from any other task
```

The lock is recursive, so the face taking it again for the interactions is fine. Other tasks
then wait at most one frame (the face's tick, plus the drawing if `update()` draws). Never
call `write()` from an interrupt: in an ISR, set a `volatile` flag and do the write in a task.

`FaceTouch` (`x`, `y`, `pressed`, plus `press()`/`release()`) counts presses, so a tap that
lands and lifts between two frames still counts.

`FaceIMU` holds an IMU reading: `update(ax, ay, az, gx, gy, gz)` with each sample
(acceleration in g, rotation in degrees per second; x to the face's right, y up, z out of the
screen). `accel()` and `rotation()` give the totals, and `samples` counts the updates so an
interaction can tell a new reading from an old one. If your IMU library works out the
orientation, pass it on too: `setOrientation(roll, pitch, yaw)` (degrees; yaw is relative to
where the IMU started) and `setHeading(deg)` (compass bearing from a magnetometer, kept in
0..360). Those are the `roll`, `pitch`, `yaw` and `heading` fields.

```cpp
FaceIMU imu;
// loop(), from your IMU library, before face.tick():
//   imu.update(ax, ay, az, gx, gy, gz);
//   imu.setOrientation(roll, pitch, yaw);   imu.setHeading(heading);   // if it has them
// an interaction: attach(const FaceIMU *imu), then e.g. if (_imu->accel() > 2.5f) ...
```

**Writing an interaction**: derive from `InteractionBase`, give it an `attach()` taking
pointers to the values it needs, and override `check()` and `perform()`. `face()` is the whole public
face (expressions, colours, mouth, `blinkEyes()`, `eyeAt()`, `eyeBounds()`, `expression()`), and
`now()` is the frame's time. Put it in the sketch folder, or in `src/interactions/ex/` to ship
it with the library as an example.

```cpp
class HappyWhenWarm : public InteractionBase {
public:
  HappyWhenWarm &attach(const int *tempC) { _temp = tempC; return *this; }
protected:
  bool check() override { return _temp && *_temp > 25 && face().expression() != Happy; }
  void perform() override { face().setEyeExpression(Happy); }
private:
  const int *_temp = nullptr;
};

int temperature;   // updated by the sketch before face.tick()
HappyWhenWarm warm;
// setup(): interactions.add(warm).attach(&temperature);
```

The pieces:

- **`Interactions<N>`** (`Interactions.h`): the list, with room for N. It registers itself with
  the face, which runs it from `tick()`.
- **`InteractionBase`**, **`FaceTouch`**, **`FaceIMU`** (`InteractionBase.h`): the base class
  and the touch and IMU inputs.
- **`FaceMutex`**, **`FaceLockGuard`** (`FaceLock.h`): the list's lock for each platform.
- **`ex/`**: the example interactions, one header each. Nothing includes them: a sketch
  includes the ones it uses (`#include <interactions/ex/EyeTouchBlink.h>`), creates an object
  and adds it. Each header's comment shows how, and every time and threshold has a setter
  (defaults in brackets below).

Interactions that show an expression for a while go back to the expression the face had
afterwards, unless something else changed it in the meantime.

**Touch** (`attach(&touch)`, a `FaceTouch`)

| Interaction | What it does |
|---|---|
| `EyeTouchBlink` | Touching an eye blinks it (`setBlinkBoth(true)`: both). Touches within `setMargin()` (20 px) of an eye count. |
| `AngerAfterEyeTouch` | On the 3rd eye touch (`setTouches()`) it turns Angry and shakes, for `setAngryTime()` (3 s). The count starts over after `setForgetTime()` (10 s) without one. Also `setShake(ms, px)`, `setMargin()`. |
| `SadnessAfterEyeTouch` | On the 3rd eye touch (`setTouches()`) it turns Sad and cries, for `setCryTime()` (4 s). Also `setForgetTime()`, `setMargin()`. |
| `PetToSleep` | 3 slow strokes (`setStrokes()`) make it Tired, then it falls asleep after `setDrowseTime()` (3 s). A stroke moves at least `setStrokeLength()` (60 px) over at least `setMinStrokeTime()` (250 ms). |
| `HappyOnGentleTap` | A tap anywhere but the eyes makes it Happy for `setHappyTime()` (2 s); another tap extends it. |
| `LookAtFinger` | While touched, the eyes look towards the finger, and straight ahead when it lifts. `setDeadZone()` (20 px) around the eyes counts as ahead. |
| `TickleToLaugh` | 4 taps (`setTaps()`) within `setWindow()` (1.5 s) make it Excited with a giggle (a small shake) for `setLaughTime()` (2 s). |

**Motion** (`attach(&imu)`, a `FaceIMU`)

| Interaction | What it does |
|---|---|
| `DizzyAfterShaking` | After `setShakeTime()` (1 s) of continuous shaking it wobbles and turns Confused for `setConfusedTime()` (3 s). Shaking is more than `setAccelThreshold()` (0.8 g) away from 1 g, or a spin faster than `setRotationThreshold()` (250 °/s); pauses shorter than `setGapTime()` (300 ms) don't break it up. |
| `SurprisedWhenPickedUp` | A jolt over `setJolt()` (0.35 g) after resting still for `setRestTime()` (1 s) makes it Surprised for `setSurprisedTime()` (1.5 s). |
| `WorriedWhenTilted` | Tilted more than `setAngle()` (30°) of roll or pitch, it turns Worried and looks towards the low side; level again, it relaxes. Needs `imu.setOrientation()`. |
| `ScaredWhenFalling` | In free fall (below `setFallG()`, 0.3 g, for `setFallTime()`, 50 ms) it turns Surprised and shakes hard for `setScaredTime()` (2 s). |
| `SleepWhenFaceDown` | Screen down (az below `setThreshold()`, -0.7 g) for `setFaceDownTime()` (3 s), it sleeps; turned over, it wakes. |
| `LookWhereTurning` | Turning faster than `setRate()` (60 °/s, about the y axis), it looks that way until `setHoldTime()` (600 ms) after the turn. `setReverse(true)` if it looks the wrong way. |

**Sound** (`attach(&level)`, an `int` the sketch updates)

| Interaction | What it does |
|---|---|
| `TalkingMouth` | The mouth opens with the level, mapped from `setRange(quiet, loud)` (0..255). Needs `addMouth(true)`; only the Neutral mouth and `setMouthCurve()` mouths open. |
| `StartledByLoudNoise` | A level more than `setJump()` (120) above its recent average, and at least `setMinLevel()` (100), makes it blink and turn Surprised for `setStartledTime()` (1.5 s). |
| `WakeOnVoice` | While asleep, a level above `setThreshold()` (150) wakes it to `setWakeExpression()` (Normal). |

**Other sensors** (`attach(&value)`, an `int` the sketch updates)

| Interaction | What it does |
|---|---|
| `SquintInBrightLight` | A light reading above `setBright()` (800) squints it (Focused); below `setDark()` (100) it gets Tired. A new level must last `setSettleTime()` (500 ms). |
| `NoticeSomeoneClose` | A distance below `setNear()` (300) shows `setNearExpression()` (Happy). Beyond `setFar()` (500) it looks left, right, then ahead for them. Readings of 0 or less are ignored. |
| `LowBatteryTired` | A battery percentage below `setLow()` (20) makes it Tired with dim eyes (`setLowColor()`, dark red); above `setLow()` + 5 it recovers, colours included. |
| `NightMode` | With the hour (0..23), from `setNight(start, end)` (22 to 7) it sleeps with dimmed eyes (`setNightColor()`), and wakes in the morning. |

**Time** (no inputs)

| Interaction | What it does |
|---|---|
| `EmotionColor` | The eye colour follows the expression, fading: Angry red, Excited orange, Happy yellow, Disgust green, Sad blue, Worried grey; others fade back to the eyes' own colour or `setBaseColor()`. `setColor()` / `clearColor()` change the table. |
| `Boredom` | No change of expression for `setBoredTime()` (3 min) makes it Skeptic, then Tired after `setTiredTime()` (2 min). Optionally `attach(&touch)`: a touch cheers it up. |
| `MoodDrift` | Every `setInterval(min, max)` (20..40 s), if showing `setHome()` (Normal), it drifts into a random mood (`setMoods()`; Happy, Focused, Skeptic, Excited) for `setMoodTime()` (3..6 s). |

Some pull in different directions, for example `LookAtFinger` and the face's own curiosity
both move the eyes, and `EmotionColor`, `LowBatteryTired` and `NightMode` all set eye
colours. Pick the ones that suit the robot; when two act on the same frame, the one added
later wins.

Several can share one `FaceTouch`: each counts the presses itself, so one touch can blink
an eye *and* count toward a tantrum.

## Tests

Host tests, no board needed. The tests use ZGFX as a reference renderer (the library does
not), so check it out next to this repo:

```
g++ -std=c++17 -Wall -fsanitize=address,undefined -I test/stub -I src -I ../ZGFX/src test/face_host_test.cpp src/*.cpp src/canvas/*.cpp $(find ../ZGFX/src -name '*.cpp') -o face_test && ./face_test
```

The interactions under several threads (standing in for RTOS tasks), with ThreadSanitizer.
Other threads write inputs, switch an interaction on and off and change the face, while the
face runs; every value must arrive whole and ThreadSanitizer must report no data race:

```
g++ -std=c++17 -g -O1 -fsanitize=thread -I test/stub -I src -I ../ZGFX/src test/interaction_thread_test.cpp src/*.cpp src/canvas/*.cpp $(find ../ZGFX/src -name '*.cpp') -o thread_test -pthread && ./thread_test
```

(On newer Linux kernels ThreadSanitizer may need address randomisation off: run it with
`setarch $(uname -m) -R ./thread_test`.)

## License

Apache 2.0.
