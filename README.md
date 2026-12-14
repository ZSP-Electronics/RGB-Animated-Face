# RGB-Animated-Face

An animated robot face for RGB565 screens: two eyes with lids, an optional mouth,
13 expressions, blinking and looking around, all with eased motion.

![screenshot](assets/face_image.jpg)

Version 2 renders through [ZGFX](https://github.com/ZSP-Electronics/ZGFX) and repaints only
the parts of the face that moved. Version 0.1 drew through Arduino_GFX and is kept at the
`v0.1` tag.

## Install (PlatformIO)

```ini
lib_deps =
    https://github.com/ZSP-Electronics/RGB-Animated-Face.git#v2.0.0
```

ZGFX comes with it (pinned in `library.json`). Pin a tag rather than tracking `main`, so a
project keeps building with the version it was tested against; update by changing the tag.

While changing the library itself, point a project at your local checkout instead, so edits
show up without a release:

```ini
lib_deps =
    symlink://C:/path/to/RGB-Animated-Face
    symlink://C:/path/to/ZGFX
```

## Two ways to draw

**ZGFX widget** (recommended). `RoboFaceWidget` is a `zgfx::Widget`: add it to a
`zgfx::Screen` and call `tick()` once per frame. It marks only what moved as dirty, and
tapping an eye blinks it.

```cpp
#include <RoboFaceWidget.h>

RoboFaceWidget face(zgfx::Rect{0, 0, 448, 368});
screen.add(&face);
face.face().setEyeExpression(Happy);
// each frame:
face.tick();
```

**TFT_eSPI sprite**. Compiled when TFT_eSPI is in the project. `begin(&sprite)`, then
`update()` every loop and push the sprite as usual. `update()` renders a frame only when
something moved, in the sprite's own byte order. See `examples/TFT_eSPI_Sprite`.

```cpp
RGBroboFace face;
face.begin(&spr);   // a 16-bit sprite
// each loop:
face.update();
spr.pushSprite(0, 0);
```

Also included: `ListeningIndicator.h`, a dot that flares with a 0..255 audio level (for
showing that a robot is hearing you).

## Tests

Host tests, no board needed. With ZGFX checked out next to this repo:

```
g++ -std=c++17 -Wall -fsanitize=address,undefined -I test/stub -I src -I ../ZGFX/src test/face_host_test.cpp src/*.cpp ../ZGFX/src/*.cpp -o face_test && ./face_test
g++ -std=c++17 -Wall -Wextra -fsanitize=address,undefined -I src -I ../ZGFX/src test/listen_host_test.cpp ../ZGFX/src/*.cpp -o listen_test && ./listen_test
```

## License

Apache 2.0.
