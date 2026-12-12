#pragma once
// Fake of the arduino-timer API used by the sketch, driven by the shim clock.
#include <stddef.h>
#include "Arduino.h"

template <size_t N = 1, unsigned long (*time_func)() = millis, typename T = void*>
class Timer {
 public:
  typedef bool (*handler_t)(T);

  bool in(unsigned long delay, handler_t h, T opaque = T()) { return add(delay, false, h, opaque); }
  bool every(unsigned long interval, handler_t h, T opaque = T()) { return add(interval, true, h, opaque); }

  // Fires every task that is due at the current shim time.
  template <typename R = void>
  void tick() {
    unsigned long now = time_func();
    for (size_t i = 0; i < N; ++i) {
      Task& t = tasks[i];
      if (!t.used || (long)(now - t.due) < 0) continue;
      bool keep = t.h(t.opaque);
      if (t.repeat && keep) t.due += t.interval;
      else t.used = false;
    }
  }

 private:
  struct Task {
    bool used = false, repeat = false;
    unsigned long due = 0, interval = 0;
    handler_t h = nullptr;
    T opaque = T();
  };
  Task tasks[N];

  bool add(unsigned long delay, bool repeat, handler_t h, T opaque) {
    for (size_t i = 0; i < N; ++i) {
      if (tasks[i].used) continue;
      tasks[i].used = true;
      tasks[i].repeat = repeat;
      tasks[i].interval = delay;
      tasks[i].due = time_func() + delay;
      tasks[i].h = h;
      tasks[i].opaque = opaque;
      return true;
    }
    return false;
  }
};
