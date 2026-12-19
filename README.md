# RGB-Animated-Face

An animated robot face for RGB565 screens: two eyes with lids, an optional mouth,
14 expressions, blinking and looking around, all with eased motion.

![screenshot](assets/face_image.jpg)

The face depends on no graphics library. It draws through a small `FaceCanvas` interface,
and adapters connect that to TFT_eSPI, Adafruit_GFX, Arduino_GFX, LovyanGFX or
[ZGFX](https://github.com/ZSP-Electronics/ZGFX). It reports which parts moved, so only those
need repainting. Version 2.0 required ZGFX and is kept at the `v2.0.0` tag; version 0.1 drew
through Arduino_GFX and is kept at the `v0.1` tag.

## Expressions

`setEyeExpression()` sets one of 14 expressions (`eEmotions`); the face eases into it.

![eye expressions](assets/eye_expressions.png)

With `addMouth(true)`, each expression also sets a mouth (`MouthShape`): Smile for Happy and
Excited, Surprised for Surprised, Frown for Annoyed, Angry, Furious, Disgust and Sad, and
Neutral for the rest. Call `setMouthShape()` after `setEyeExpression()` to pick a different
one. The Neutral mouth also opens with `setMouthOpen(0..255)` (for example from an audio
level while speaking), shown in the last four panels.

![eye and mouth expressions](assets/face_expressions.png)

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
    https://github.com/ZSP-Electronics/RGB-Animated-Face.git#v2.1.0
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
| `src/interactions/` | Optional behaviours the face runs every frame: an `if` and an action each, fed by lock-protected values from the sketch; see [Interactions](#interactions). |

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
face on a `zgfx::Screen`, wrap it in a small `zgfx::Widget` (`test/face_host_test.cpp` has a
20-line one).

**Another target**: derive from `FaceCanvas` and implement `clear`, `fillRoundRect` and
`drawLine` (RGB565 colours). `fillPolygon`, used for the eyelids, has a built-in scanline
fill; override it if your library has its own (`ZgfxCanvas` uses ZGFX's). Override
`fillRoundRectGradient` too if it can fill gradients (otherwise gradient eyes are one colour). The face hands
over only valid shapes, with the corner radius already clamped.

## Interactions

An interaction is an `if` and an action that the face checks every frame: "if an eye was
touched, blink it". Interactions are optional and kept out of the face classes, so each
robot picks its own. The library ships some (`EyeTouchBlink` so far), and a sketch can add
its own the same way.

```cpp
#include <RGBRoboFace.h>
#include <interactions/Interactions.h>

RGBroboFace face;
Interactions<4> interactions(face);   // room for 4, fixed here (no heap)

SharedTouch touch;                     // values the sketch shares with the interactions
EyeTouchBlink eyeTouch;

void setup() {
  // ... face.begin(...) ...
  interactions.add(eyeTouch).attach(&touch);   // add, then attach its inputs
}

void loop() {
  // from this task, another task, or an interrupt (coordinates relative to the face):
  if (panelTouched) touch.press(x, y); else touch.release();
  face.tick();                                 // runs the interactions, then animates
}
```

Each frame, before the face moves, `tick()` runs `if (check()) perform();` for every enabled
interaction, in the order they were added. While running, `add()`, `remove()` and `clear()`
change the set; `add()` does nothing when the list is full (check `added()`).

**Switching one off** is one line, and its logic stays in place:

```cpp
eyeTouch.isEnabled(false);                                    // off from the next frame
eyeTouch.isEnabled(true);                                     // back on
interactions.add(eyeTouch).attach(&touch).isEnabled(false);   // set up, but starts off
```

A disabled interaction stays in the list (keeping its place and its inputs) but is not
checked. `isEnabled(bool)` is safe from any task or interrupt; `isEnabled()` with no
argument says whether it is on.

**Safe with an RTOS.** An interaction's inputs are `SharedValue<T>`s, never plain pointers, and
every `set()`/`get()` holds a lock, so the face never reads half of an update (an x from one
touch and a y from the next). On ESP32 that lock is a FreeRTOS spinlock, safe across both cores
and from interrupts. The list itself is guarded by a FreeRTOS mutex: a task that adds or
removes an interaction waits for a running frame to finish, so once `remove()` returns, the
interaction can be destroyed. `isEnabled(bool)` is atomic. (On boards without an RTOS the lock
turns interrupts off briefly and the list needs none.) The face itself is not locked: call
`tick()`, `render()` and the setters from one task, and let interactions change the face from
`perform()`, which runs in that task.

`SharedTouch` counts presses, so a tap that lands and lifts between two frames still counts.

**Writing an interaction**: derive from `InteractionBase`, give it an `attach()` taking the
`SharedValue`s it needs, and override `check()` and `perform()`. `face()` is the whole public
face (expressions, colours, mouth, `blinkEyes()`, `eyeAt()`, `eyeBounds()`, `expression()`), and
`now()` is the frame's time. Put it in the sketch folder, or in `src/interactions/ex/` (and
include it from `Interactions.h`) to ship it with the library as an example.

```cpp
class WakeOnVoice : public InteractionBase {
public:
  WakeOnVoice &attach(const SharedValue<int> *level) { _level = level; return *this; }
protected:
  bool check() override { return _level && _level->get() > 600 && face().expression() == Sleep; }
  void perform() override { face().setEyeExpression(Happy); }
private:
  const SharedValue<int> *_level = nullptr;
};

SharedValue<int> micLevel;   // micLevel.set(level) from the audio task
WakeOnVoice wake;
// setup(): interactions.add(wake).attach(&micLevel);
```

The pieces:

- **`Interactions<N>`** (`Interactions.h`): the list, with room for N. It registers itself with
  the face, which runs it from `tick()`.
- **`InteractionBase`** (`InteractionBase.h`): the base class.
- **`SharedValue<T>`, `SharedTouch`** (`SharedValue.h`): the lock-protected values.
- **`FaceLock.h`**: the locks for each platform (ESP32, other Arduino, PC).
- **`ex/`**: the example interactions. `Interactions.h` includes them, so a sketch only
  includes `Interactions.h`; they are only class declarations, and none is created or added
  until the sketch does it. Each has a switch, 1 (included, the default) or 0 (left out):

  ```cpp
  #define INTERACTION_EYE_TOUCH_BLINK 1
  #define INTERACTION_ANGER_AFTER_EYE_TOUCH 1
  #define INTERACTION_SADNESS_AFTER_EYE_TOUCH 0   // e.g. leave this one out
  #define INTERACTION_EMOTION_COLOR 1
  #include <interactions/Interactions.h>
  ```

  Set them in `Interactions.h`, before the include in the sketch, or as build flags
  (PlatformIO: `build_flags = -D INTERACTION_SADNESS_AFTER_EYE_TOUCH=0`).
- **`EyeTouchBlink`** (`ex/EyeTouchBlink.h`): a new press on an eye (within `setMargin()` px, 20 by
  default) blinks it, or both eyes with `setBlinkBoth(true)`.
- **`AngerAfterEyeTouch`** (`ex/AngerAfterEyeTouch.h`): `AngerAfterEyeTouch anger(5);` gets
  Angry and shakes on the 5th eye touch, stays angry for `setAngryTime()` (3 s), then goes back
  to the expression it had. Also `setShake(ms, px)`, `setForgetTime()` (the count starts over
  after 10 s without an eye touch), `setMargin()`.
- **`SadnessAfterEyeTouch`** (`ex/SadnessAfterEyeTouch.h`): `SadnessAfterEyeTouch sadness(3);`
  turns Sad and cries (tears falling from the eyes) on the 3rd eye touch, for `setCryTime()`
  (4 s), then dries up and goes back. Also `setForgetTime()`, `setMargin()`.
- **`EmotionColor`** (`ex/EmotionColor.h`): the eye colour follows the expression, fading from
  one to the next: Angry red, Excited orange, Happy yellow, Disgust green, Sad blue, Worried
  grey. Other expressions fade back to the eyes' own colour (whatever the sketch set,
  gradients included), or to `setBaseColor()`. `setColor(emotion, color)` and
  `clearColor(emotion)` change the table. It needs no inputs: `interactions.add(emotionColor);`

Several can share one `SharedTouch`: each counts the presses itself, so one touch can blink
an eye *and* count toward a tantrum.

## Tests

Host tests, no board needed. The tests use ZGFX as a reference renderer (the library does
not), so check it out next to this repo:

```
g++ -std=c++17 -Wall -fsanitize=address,undefined -I test/stub -I src -I ../ZGFX/src test/face_host_test.cpp src/*.cpp src/canvas/*.cpp src/interactions/*.cpp $(find ../ZGFX/src -name '*.cpp') -o face_test && ./face_test
```

The interactions under several threads (standing in for RTOS tasks), with ThreadSanitizer:

```
g++ -std=c++17 -g -O1 -fsanitize=thread -I test/stub -I src -I ../ZGFX/src test/interaction_thread_test.cpp src/*.cpp src/canvas/*.cpp src/interactions/*.cpp $(find ../ZGFX/src -name '*.cpp') -o thread_test -pthread && ./thread_test
```

(On newer Linux kernels ThreadSanitizer may need address randomisation off: run it with
`setarch $(uname -m) -R ./thread_test`.)

## License

Apache 2.0.
