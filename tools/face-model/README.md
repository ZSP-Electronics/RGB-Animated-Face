# Training the robot's face

You show the robot how its face should look in different situations, and a small model learns
the pattern. The model starts from the hand-made rules in `FaceMarionette` and learns what you
changed, so it behaves like the rules until you teach it something else.

You need a web browser, Python 3 and numpy. No GPU: training takes seconds.

## 1. Make examples

Open `pose_tool.html` by double-clicking it. The preview is the library itself, so the robot
draws the same face.

1. Press **Random situation**, or set the sliders on the left: a mood, and what the robot senses.
2. The face starts as the rules have it. Move the sliders on the right until it looks right to
   you. If it already does, leave it. Green is the value now, and **Start** beside it is what the
   situation gave: click it to put that slider back.
3. Press **Save example, next situation** and repeat.
4. Press **Save training file** at the end. You get `face_examples.json`. The page also keeps
   your work in the browser, and **Open training file** adds a file's examples to it.

What makes good examples:

- **Aim for 100 or more.** Fewer than 30 is rarely enough to beat the rules.
- **Be consistent.** If a touch makes a happy robot smile wider, do it every time you see one.
- **Show each reaction 10 times or more**, with different moods and strengths.
- **Save faces you left alone too.** They teach the model where not to change anything.

## 2. Train

In PowerShell, from this folder. The first line is needed once:

```powershell
py -m pip install numpy
py train.py "$env:USERPROFILE\Downloads\face_examples.json"
```

If `py` is not found, use `python` instead.

It trains on four fifths of your examples, checks the rest, and does that five times so that
every example gets checked. Then it prints how far the rules and the model were from your
poses. Lower is better:

```
  hand-made rules  4.34
  trained model    2.82
The model is 35% closer to your poses than the rules.
```

If the model is not clearly better, nothing is written. Add more examples and run it again.
Otherwise it writes two files here:

| File | For |
| --- | --- |
| `face_model.json` | The pose tool |
| `face_model.h` | The robot: about 3,000 weights, 12 KB of flash |

## 3. Look at it

In the pose tool, press **Open trained model** and pick `face_model.json`. Try random situations
and switch between **Rules** and **Trained model**. Where the model is wrong, press **Start from
model**, fix the face, save the example and train again. This is the quickest way to improve it.

## Colors

The face takes the color of its mood, and mixed moods mix their colors. Colors are not
trained: click the color next to a mood in the pose tool to change it, then press **Save
colors**. Copy the `face_colors.h` you get next to your sketch. `examples/FaceMarionette` uses
it when it is there; in your own sketch, include it and call `applyFaceColors(marionette)` in
`setup()`.

## 4. Put it on the robot

Copy `face_model.h` next to your sketch. `examples/FaceMarionette` uses it when it is there.
In your own sketch:

```cpp
#include <marionette/FaceMarionette.h>
#include "face_model.h"

marionette.setModel(&faceModel);   // once, in setup()

FaceInputs in;                     // every loop: what the robot senses now
in.touched = touch.pressed;
marionette.setInputs(in);
```

`FaceInputs` in `src/marionette/FaceModel.h` gives the scale of every input. The robot must use
the same scales as the pose tool, or the model sees situations it was never taught.
`setModel(nullptr)` goes back to the rules.

## Good to know

- An example is one still face. The model does not learn movements; it reacts over time only
  through inputs that change, such as "touched just now" fading over 5 seconds.
- Blinks are not learned. The robot's voice opens the mouth on top of the model.
- A model only fits the library version it was made for. After a change to the inputs or the
  pose, the build stops and asks you to train again.
- After changing the library, rebuild the pose tool with `build.sh` (needs Emscripten).
