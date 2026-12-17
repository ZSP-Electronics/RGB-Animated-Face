#ifndef FACE_LOCK_H
#define FACE_LOCK_H

// The two locks interactions use, for each platform.
//
//   FaceSpinLock  guards a SharedValue: held only to copy a value in or out. Safe across
//                 both ESP32 cores and from interrupts.
//   FaceFlag      an on/off switch (InteractionBase::isEnabled).
//   FaceMutex     guards the interaction list: held for a whole frame of interactions, so a
//                 task that adds or removes one waits until the frame is done. Recursive, so
//                 an interaction may remove itself (or add another) from perform(). Not for
//                 interrupts.
//
//   ESP32 (FreeRTOS)  portMUX spinlock / FreeRTOS recursive mutex (statically allocated)
//   other Arduino     interrupts off / nothing (no RTOS: one task, plus interrupts)
//   PC (host tests)   std::mutex / std::recursive_mutex

#if defined(ESP32)
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

class FaceSpinLock {
public:
  FaceSpinLock() { portMUX_INITIALIZE(&_mux); }
  void lock() { portENTER_CRITICAL_SAFE(&_mux); }
  void unlock() { portEXIT_CRITICAL_SAFE(&_mux); }

private:
  portMUX_TYPE _mux;
};

class FaceMutex {
public:
  FaceMutex() { _h = xSemaphoreCreateRecursiveMutexStatic(&_buf); }
  void lock() { xSemaphoreTakeRecursive(_h, portMAX_DELAY); }
  void unlock() { xSemaphoreGiveRecursive(_h); }

private:
  StaticSemaphore_t _buf;
  SemaphoreHandle_t _h;
};

#elif defined(ARDUINO)
#include <Arduino.h>

class FaceSpinLock {
public:
#if defined(__AVR__)
  void lock() {
    const uint8_t s = SREG;  // put interrupts back the way they were (an ISR has them off)
    cli();
    _sreg = s;
  }
  void unlock() { SREG = _sreg; }

private:
  uint8_t _sreg = 0;
#else
  void lock() { noInterrupts(); }
  void unlock() { interrupts(); }
#endif
};

class FaceMutex {
public:
  void lock() {}
  void unlock() {}
};

#else
#include <mutex>

class FaceSpinLock {
public:
  void lock() { _m.lock(); }
  void unlock() { _m.unlock(); }

private:
  std::mutex _m;
};

class FaceMutex {
public:
  void lock() { _m.lock(); }
  void unlock() { _m.unlock(); }

private:
  std::recursive_mutex _m;
};
#endif

// An on/off flag any task or interrupt may set: atomic where the platform has <atomic>
// (ESP32, PC), a volatile byte elsewhere (single core, where a byte write is atomic).
#if defined(ESP32) || !defined(ARDUINO)
#include <atomic>
class FaceFlag {
public:
  explicit FaceFlag(bool v) : _v(v) {}
  void set(bool v) { _v.store(v); }
  bool get() const { return _v.load(); }

private:
  std::atomic<bool> _v;
};
#else
class FaceFlag {
public:
  explicit FaceFlag(bool v) : _v(v) {}
  void set(bool v) { _v = v; }
  bool get() const { return _v; }

private:
  volatile bool _v;
};
#endif

// Holds a lock for the rest of the scope.
template <class Lock>
class FaceLockGuard {
public:
  explicit FaceLockGuard(Lock &l) : _l(l) { _l.lock(); }
  ~FaceLockGuard() { _l.unlock(); }
  FaceLockGuard(const FaceLockGuard &) = delete;
  FaceLockGuard &operator=(const FaceLockGuard &) = delete;

private:
  Lock &_l;
};

#endif
