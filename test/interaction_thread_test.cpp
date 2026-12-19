// Interactions under several threads, standing in for RTOS tasks. While this thread runs the
// face (inside the list's lock, so other threads may change the face too):
//   - one thread writes a FaceTouch, a FaceIMU and a pair of ints through write()
//   - one switches an interaction on and off with isEnabled()
//   - one changes the face's expression through write()
// Every value must arrive whole (never half of one write and half of the next). Build it
// with ThreadSanitizer, which also reports any access that is not protected:
//   g++ -std=c++17 -g -O1 -fsanitize=thread -I test/stub -I src -I ../ZGFX/src test/interaction_thread_test.cpp src/*.cpp src/canvas/*.cpp $(find ../ZGFX/src -name '*.cpp') -o thread_test -pthread && ./thread_test
// (On newer Linux kernels ThreadSanitizer may need: setarch $(uname -m) -R ./thread_test)

#include "RGBRoboFace.h"
#include "interactions/Interactions.h"
#include <atomic>
#include <thread>

unsigned long g_millis = 0;  // only this thread moves time

struct Pair {
  int32_t a;
  int32_t b;  // always -a
};

// Reads every input each frame and counts any torn read.
struct Watcher : InteractionBase {
  const Pair *pair = nullptr;
  const FaceTouch *touch = nullptr;
  const FaceIMU *imu = nullptr;
  long reads = 0, torn = 0;
  bool check() override {
    reads++;
    if (pair->a != -pair->b) torn++;
    if (touch->x != touch->y) torn++;
    if (imu->ax != -imu->ay || imu->roll != imu->ax) torn++;
    return false;
  }
  void perform() override {}
};

struct Ticker : InteractionBase {
  long performs = 0;
  bool check() override { return true; }
  void perform() override { performs++; }
};

int main() {
  RGBroboFace face(240, 160);
  face.begin(240, 160);
  Interactions<4> list(face);
  Pair pair{0, 0};
  FaceTouch touch;
  FaceIMU imu;
  Watcher watcher;
  watcher.pair = &pair;
  watcher.touch = &touch;
  watcher.imu = &imu;
  Ticker toggled;
  list.add(watcher);
  list.add(toggled);

  std::atomic<bool> stop(false);
  std::thread inputs([&] {
    for (int32_t i = 1; !stop; i++) {
      list.write([&] {
        pair = Pair{i, -i};
        touch.press(i % 200, i % 200);
        if (i % 7 == 0) touch.release();
        imu.update((float)i, (float)-i, 1, 0, 0, 0);
        imu.setOrientation((float)i, 0, 0);
      });
    }
  });
  std::thread switcher([&] {
    for (int i = 0; !stop; i++) toggled.isEnabled(i & 1);
  });
  std::thread moods([&] {
    for (int i = 0; !stop; i++) list.write([&] { face.setEyeExpression(i & 1 ? Happy : Sad); });
  });

  const int FRAMES = 20000;
  for (int i = 0; i < FRAMES; i++) {
    g_millis += 20;
    list.write([&] { face.tick(); });  // the face inside the lock: other threads may change it
  }
  stop = true;
  inputs.join();
  switcher.join();
  moods.join();

  const bool ok = watcher.reads == FRAMES && watcher.torn == 0;
  printf("%ld reads, %ld torn, toggled ran %ld times: %s\n", watcher.reads, watcher.torn,
         toggled.performs, ok ? "ok" : "FAILED");
  return ok ? 0 : 1;
}
