# RGB-Animated-Face

An animated robot face for RGB565 screens: two eyes with lids, an optional mouth,
13 expressions, blinking and looking around, all with eased motion.

![screenshot](assets/face_image.jpg)

The face depends on no graphics library. It draws through a small `FaceCanvas` interface,
and adapters connect that to TFT_eSPI, Adafruit_GFX, Arduino_GFX, LovyanGFX or
[ZGFX](https://github.com/ZSP-Electronics/ZGFX). It reports which parts moved, so only those
need repainting. Version 2.0 required ZGFX and is kept at the `v2.0.0` tag; version 0.1 drew
through Arduino_GFX and is kept at the `v0.1` tag.

## Expressions

`setEyeExpression()` sets one of 13 expressions (`eEmotions`); the face eases into it.

![eye expressions](assets/eye_expressions.png)

With `addMouth(true)`, each expression also sets a mouth (`MouthShape`): Smile for Happy and
Excited, Surprised for Surprised, Frown for Annoyed, Angry, Furious, Disgust and Sad, and
Neutral for the rest. Call `setMouthShape()` after `setEyeExpression()` to pick a different
one. The Neutral mouth also opens with `setMouthOpen(0..255)` (for example from an audio
level while speaking), shown in the last four panels.

![eye and mouth expressions](assets/face_expressions.png)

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
| `src/Animated_Face.h/.cpp` | Base class. Builds the face (eyes, eyelids, optional mouth), its colours and position, and animates it: eased motion, blinking (auto-blinker), looking around (curiosity), and rendering through a `FaceCanvas` with dirty rectangles. Knows nothing about emotions, input or graphics libraries. |
| `src/RGBRoboFace.h/.cpp` | `RGBroboFace`, derived from `Animated_Face`. Defines the emotions (`eEmotions`) and the eyelid shapes for each one (`setEyeExpression()`), plus the optional TFT_eSPI sprite target. This is the class a sketch uses. |
| `src/canvas/` | `FaceCanvas`, the interface the face draws through, and header-only adapters for real targets; see [Drawing](#drawing). |
| `src/interactions/` | Optional behaviours that respond to input (touch, timers, calls from the sketch). Each interaction is its own class; see [Interactions](#interactions). |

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

**ZGFX** (2.0 or later) with `ZgfxCanvas`. It honours the `zgfx::Canvas` clip, so a `zgfx::Screen` can
repaint only the dirty areas; `toZgfx()` converts a `FaceRect` for `invalidate()`. To put the
face on a `zgfx::Screen`, wrap it in a small `zgfx::Widget` (`test/face_host_test.cpp` has a
20-line one).

**Another target**: derive from `FaceCanvas` and implement `clear`, `fillRoundRect` and
`drawLine` (RGB565 colours). `fillPolygon`, used for the eyelids, has a built-in scanline
fill; override it if your library has its own (`ZgfxCanvas` uses ZGFX's). The face hands
over only valid shapes, with the corner radius already clamped.

## Interactions

Behaviour that not every robot wants (touching an eye to make it blink, for example) is kept
out of the face classes and lives in `src/interactions/` instead.

- **`InteractionBase`** (`InteractionBase.h/.cpp`) is the base class. It has a name, can be enabled or disabled, can fire a
  callback (`setCallback()` / `notify()`), and can be triggered from code with `activate(arg)`.
  A subclass overrides only the hooks it needs: `onTouch()`, `onUpdate()`, `onActivate()`,
  `onAttach()`, `onDetach()`. Protected helpers give it the face (`face()`), eye geometry
  (`eyeBounds()`, `eyeAt()`, `hasEye()`) and eye animation (`blinkEyes()`, `closeEyes()`,
  `openEyes()`, `eyeBlinking()`).
- **`InteractionManager`** holds the interactions for one face, in the order they were added.
  `touch()` offers a touch to each one until one handles it; the one that handles a Down gets
  the Move and Up events that follow. `update(now)` runs every enabled interaction once per
  loop. `find(name)` and `activate(name, arg)` reach one by name. Nothing is allocated: the
  list is linked through the interactions, and an interaction removes itself when destroyed.
- **`EyeTouchBlink`**: touching an eye blinks that eye (or both, with `setBlinkBoth(true)`)
  and calls the callback with `LEFT` or `RIGHT`. `activate(LEFT | RIGHT | -1)` blinks without
  a touch.

```cpp
#include <RGBRoboFace.h>
#include <interactions/Interactions.h>

RGBroboFace face;
InteractionManager interactions(face);
EyeTouchBlink eyeTouch;

void setup() {
  // ... face.begin(...) ...
  interactions.add(eyeTouch);
}

void loop() {
  // touch coordinates relative to the face's top-left corner:
  if (touched) interactions.touch(TouchInput::Down, x, y);
  interactions.update(millis());
}
```

To add an interaction: create `src/interactions/MyInteraction.h/.cpp`, derive from
`InteractionBase` with a unique name, override the hooks it needs, and add its header to
`src/interactions/Interactions.h`.

## Tests

Host tests, no board needed. The tests use ZGFX as a reference renderer (the library does
not), so check it out next to this repo:

```
g++ -std=c++17 -Wall -fsanitize=address,undefined -I test/stub -I src -I ../ZGFX/src test/face_host_test.cpp src/*.cpp src/canvas/*.cpp src/interactions/*.cpp $(find ../ZGFX/src -name '*.cpp') -o face_test && ./face_test
```

## License

Apache 2.0.
