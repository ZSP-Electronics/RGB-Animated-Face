// The pose tool's engine: the library itself, compiled for the web page. See build.sh.
#include <RGBRoboFace.h>
#include <canvas/ZgfxCanvas.h>
#include <interactions/Interactions.h>
#include <marionette/FaceMarionette.h>
#include <emscripten/emscripten.h>
#include <new>

unsigned long g_millis = 0;

static const int SIZE = 480;
static uint16_t pixels[SIZE * SIZE];
static uint32_t rgba[SIZE * SIZE];

struct Puppet {
  RGBroboFace face;
  Interactions<1> list;
  FaceMarionette m;
  Puppet() : list(face) {
    face.begin(SIZE, SIZE);
    face.addMouth(true, 40);
    FaceSize s;  // the robot's own proportions
    s.eyeWidth = 130;
    s.eyeHeight = 160;
    s.eyeRadius = 40;
    s.eyeSpacing = 20;
    s.mouthWidth = 140;
    s.mouthHeight = 60;
    list.add(m).setSize(s).setMoodTime(120).setPoseTimeout(65535).useMoodColors();
  }
};
static Puppet shown;

static float io[256];  // the page writes arguments and reads results here
static float *weights = nullptr;
alignas(FaceModel) static unsigned char modelMem[sizeof(FaceModel)];
static FaceModel *model = nullptr;

// io: 14 mood levels, then the FaceInputs. Leaves the pose in io.
static void solve(bool useModel) {
  float levels[EMOTIONS_COUNT] = {0};
  static FaceMarionette *quiet = nullptr;  // only for its rules
  static RGBroboFace qf;
  static Interactions<1> ql(qf);
  if (!quiet) {
    qf.begin(SIZE, SIZE);
    quiet = new FaceMarionette();
    ql.add(*quiet).setMoodTime(0);
  }
  FaceInputs in;
  for (int i = 0; i < FaceModel::MOODS; i++) quiet->setMood((eEmotions)(i + 1), levels[i + 1] = io[i]);
  for (int i = 0; i < FaceInputs::COUNT; i++) in.set(i, io[FaceModel::MOODS + i]);
  quiet->setInputs(in);
  // A clock of its own, always moving on: a face skips a tick() that comes too early.
  static unsigned long clock = 0;
  const unsigned long keep = g_millis;
  g_millis = clock += 1000;
  qf.tick();
  g_millis = keep;
  FacePose p = quiet->rules();
  if (useModel && model) model->correct(levels, in, p);
  for (int i = 0; i < FacePose::COUNT; i++) io[i] = p.get(i);
}

extern "C" {
EMSCRIPTEN_KEEPALIVE float *buffer() { return io; }
EMSCRIPTEN_KEEPALIVE int inputs() { return FaceModel::INPUTS; }
EMSCRIPTEN_KEEPALIVE int outputs() { return FaceModel::OUTPUTS; }
EMSCRIPTEN_KEEPALIVE int format() { return FaceModel::FORMAT; }
EMSCRIPTEN_KEEPALIVE void range(int i) { FacePose::range(i, io[0], io[1]); }
EMSCRIPTEN_KEEPALIVE void rules() { solve(false); }
EMSCRIPTEN_KEEPALIVE void modelPose() { solve(true); }
EMSCRIPTEN_KEEPALIVE void setPose() {
  FacePose p;
  for (int i = 0; i < FacePose::COUNT; i++) p.set(i, io[i]);
  shown.m.setPose(p);
}
// io: the 14 mood levels. Only the colour of the shown face follows them; its pose is set.
EMSCRIPTEN_KEEPALIVE void setMoods() {
  for (int i = 0; i < FaceModel::MOODS; i++) shown.m.setMood((eEmotions)(i + 1), io[i]);
}
EMSCRIPTEN_KEEPALIVE void setColor(int emotion, int rgb565) { shown.m.setMoodColor((eEmotions)emotion, (uint16_t)rgb565); }
EMSCRIPTEN_KEEPALIVE int builtInColor(int emotion) { return expressionColor((eEmotions)emotion); }
EMSCRIPTEN_KEEPALIVE void blink() { shown.face.blinkEyes(); }
EMSCRIPTEN_KEEPALIVE float *weightBuffer(int hidden) {
  model = nullptr;
  delete[] weights;
  weights = nullptr;
  if (hidden < 1 || hidden > FaceModel::MAX_HIDDEN) return nullptr;
  return weights = new float[FaceModel::weightCount(hidden)];
}
EMSCRIPTEN_KEEPALIVE int weightCount(int hidden) { return (int)FaceModel::weightCount(hidden); }
EMSCRIPTEN_KEEPALIVE int useWeights(int hidden) {
  model = new (modelMem) FaceModel(weights, FaceModel::weightCount(hidden), hidden);
  return model->ready();
}
// Moves the face on by ms and draws it: returns the picture, 480 x 480 RGBA.
EMSCRIPTEN_KEEPALIVE uint32_t *frame(int ms) {
  g_millis += ms;
  shown.face.tick();
  zgfx::Canvas c(pixels, SIZE, SIZE);
  ZgfxCanvas canvas(c);
  shown.face.render(canvas);
  for (int i = 0; i < SIZE * SIZE; i++) {
    const uint16_t p = pixels[i];
    rgba[i] = 0xFF000000u | (uint32_t)((p & 0x1F) * 255 / 31) << 16 | (uint32_t)((p >> 5 & 0x3F) * 255 / 63) << 8 | (uint32_t)((p >> 11) * 255 / 31);
  }
  return rgba;
}
}
