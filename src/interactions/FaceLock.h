#ifndef FACE_LOCK_H
#define FACE_LOCK_H

// The lock an Interactions list uses to be safe with an RTOS: held while the face runs the
// interactions, and by any other task that writes their inputs (Interactions::write()).
// Recursive, so the task that holds it may take it again (an interaction that adds another,
// or a sketch that runs face.update() inside write()).
//
//   ESP32 (FreeRTOS)  a FreeRTOS recursive mutex, statically allocated (no heap)
//   PC (host tests)   std::recursive_mutex
//   other Arduino     nothing: one task, so there is nothing to lock against
//
// Tasks only: never from an interrupt (a FreeRTOS mutex cannot be taken there).

#if defined(ESP32)
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

class FaceMutex {
public:
  FaceMutex() { _h = xSemaphoreCreateRecursiveMutexStatic(&_buf); }
  void lock() { xSemaphoreTakeRecursive(_h, portMAX_DELAY); }
  void unlock() { xSemaphoreGiveRecursive(_h); }
  FaceMutex(const FaceMutex &) = delete;
  FaceMutex &operator=(const FaceMutex &) = delete;

private:
  StaticSemaphore_t _buf;
  SemaphoreHandle_t _h;
};

#elif defined(ARDUINO)

class FaceMutex {
public:
  void lock() {}
  void unlock() {}
};

#else
#include <mutex>

class FaceMutex {
public:
  void lock() { _m.lock(); }
  void unlock() { _m.unlock(); }

private:
  std::recursive_mutex _m;
};
#endif

// Holds a FaceMutex for the rest of the scope.
class FaceLockGuard {
public:
  explicit FaceLockGuard(FaceMutex &m) : _m(m) { _m.lock(); }
  ~FaceLockGuard() { _m.unlock(); }
  FaceLockGuard(const FaceLockGuard &) = delete;
  FaceLockGuard &operator=(const FaceLockGuard &) = delete;

private:
  FaceMutex &_m;
};

#endif
