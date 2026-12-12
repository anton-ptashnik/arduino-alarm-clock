#pragma once
// Bell on/off with duration. Needs Arduino.h (digitalWrite) and a Timer type (arduino-timer or the test fake).

template <int PIN, class TimerT>
inline void ringStart(TimerT& timer, unsigned short durationMillis) {
  digitalWrite(PIN, HIGH);
  timer.in(durationMillis, [](void*) -> bool {
    digitalWrite(PIN, LOW);
    return false;
  });
}
