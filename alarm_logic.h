#pragma once
// Arduino-free alarm scheduling logic. Shared by the sketch and the host tests.

#include "parsing.h"

struct AlarmState {
  unsigned short dayOfWeek, minute;  // dayOfWeek 0 = Monday
  const short* next;                 // next alarm in the current day's list (or the end flag)
  const DaySchedule* week;           // DAYS_PER_WEEK entries, owned by the caller
};

/*
Initialises the state at the given (already elapsed) minute. Alarms at or before that
minute are skipped: the first tick moves to the following minute.
*/
inline void alarmInit(AlarmState* s, const DaySchedule week[DAYS_PER_WEEK], byte dow, unsigned short minute) {
  s->week = week;
  s->dayOfWeek = dow % DAYS_PER_WEEK;
  s->minute = minute % MINS_PER_DAY;
  s->next = s->week[s->dayOfWeek];
  while (*s->next <= (short)s->minute && *s->next != DAILY_SCHEDULE_END_FLAG) ++s->next;
}

/*
Advances one minute. Returns true when the bell must start ringing.
*/
inline bool alarmTick(AlarmState* s) {
  s->dayOfWeek = (s->dayOfWeek + (s->minute + 1) / MINS_PER_DAY) % DAYS_PER_WEEK;
  s->minute = (s->minute + 1) % MINS_PER_DAY;
  if (s->minute == 0) s->next = s->week[s->dayOfWeek];
  if ((short)s->minute == *s->next) {
    ++s->next;
    return true;
  }
  return false;
}
