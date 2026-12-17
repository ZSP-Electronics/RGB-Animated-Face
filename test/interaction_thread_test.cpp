// Interactions under several threads, standing in for RTOS tasks: other threads write the
// shared values, switch an interaction on and off, and add/remove one, while this thread
// runs the face. Checks that every value arrives whole (never half of one write and half of
// the next). Build it with ThreadSanitizer, which also reports any unprotected access:
//   g++ -std=c++17 -g -O1 -fsanitize=thread -I test/stub -I src -I ../ZGFX/src test/interaction_thread_test.cpp src/*.cpp src/canvas/*.cpp src/interactions/*.cpp $(find ../ZGFX/src -name '*.cpp') -o thread_test -pthread && ./thread_test

#include "RGBRoboFace.h"
#include "interactions/Interactions.h"
#include <atomic>
#include <thread>

unsigned long g_millis = 0;  // only this thread moves time

struct Pair {
  int32_t a;
  int32_t b;  // always -a
};

// Reads both shared values every frame and counts any torn read.
struct Watcher : InteractionBase {
  const SharedValue<Pair> *pair = nullptr;
  const SharedTouch *touch = nullptr;
  long reads = 0, torn = 0;
  bool check() override {
    const Pair p = pair->get();
    const TouchState t = touch->get();
    reads++;
    if (p.a != -p.b || t.x != t.y) torn++;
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
  SharedValue<Pair> pair;
  SharedTouch touch;
  Watcher watcher;
  watcher.pair = &pair;
  watcher.touch = &touch;
  Ticker toggled, moved;
  list.add(watcher);
  list.add(toggled);

  std::atomic<bool> stop(false);
  std::thread values([&] {
    for (int32_t i = 1; !stop; i++) {
      pair.set(Pair{i, -i});
      touch.press(i % 200, i % 200);
      if (i % 7 == 0) touch.release();
    }
  });
  std::thread switcher([&] {
    for (int i = 0; !stop; i++) toggled.isEnabled(i & 1);
  });
  std::thread adder([&] {
    while (!stop) {
      list.add(moved);
      list.remove(moved);
    }
  });

  const int FRAMES = 20000;
  for (int i = 0; i < FRAMES; i++) {
    g_millis += 20;
    face.tick();
  }
  stop = true;
  values.join();
  switcher.join();
  adder.join();

  const bool ok = watcher.reads == FRAMES && watcher.torn == 0 && !moved.added();
  printf("%ld reads, %ld torn, toggled ran %ld times, moved ran %ld times: %s\n", watcher.reads,
         watcher.torn, toggled.performs, moved.performs, ok ? "ok" : "FAILED");
  return ok ? 0 : 1;
}
