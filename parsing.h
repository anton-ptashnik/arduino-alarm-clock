#pragma once
// Arduino-free parsing of the SD card files. Shared by the sketch and the host tests.

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef uint8_t byte;

#define MILLIS_PER_SEC 1000
#define MINS_PER_DAY (24 * 60)
#define DAYS_PER_WEEK 7
#define SECONDS_PER_MIN 60
#define DAILY_SCHEDULE_END_FLAG (-1)
#define MAX_ALARMS_PER_DAY 12
#define DEFAULT_ALARM_DURATION_MILLIS 2500

struct DateTime {
  byte hour, min, sec, dayOfWeek, dayOfMonth, month;
  unsigned short year;
};

namespace parsing_detail {
inline bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

inline const char* skipSpaces(const char* p) {
  while (isSpace(*p)) ++p;
  return p;
}

// Reads an unsigned decimal number (at most 5 digits). Returns false when there are no digits.
inline bool readNumber(const char*& p, unsigned long* out) {
  if (*p < '0' || *p > '9') return false;
  unsigned long v = 0;
  byte digits = 0;
  while (*p >= '0' && *p <= '9') {
    if (++digits > 5) return false;
    v = v * 10 + (*p - '0');
    ++p;
  }
  *out = v;
  return true;
}

inline bool contains(const short* arr, byte n, short v) {
  for (byte i = 0; i < n; ++i)
    if (arr[i] == v) return true;
  return false;
}

inline bool expect(const char*& p, char c) {
  if (*p != c) return false;
  ++p;
  return true;
}
}  // namespace parsing_detail

/*
Parses "hr:min DOW day.month.year" (e.g. "13:00 7 11.01.2026").
Returns false on malformed or out-of-range input; *out is then unspecified.
*/
inline bool parseDateTime(const char* text, DateTime* out) {
  using namespace parsing_detail;
  if (!text) return false;
  const char* p = skipSpaces(text);
  unsigned long h, mi, dow, d, mo, y;
  if (!readNumber(p, &h) || !expect(p, ':')) return false;
  if (!readNumber(p, &mi) || !isSpace(*p)) return false;
  p = skipSpaces(p);
  if (!readNumber(p, &dow) || !isSpace(*p)) return false;
  p = skipSpaces(p);
  if (!readNumber(p, &d) || !expect(p, '.')) return false;
  if (!readNumber(p, &mo) || !expect(p, '.')) return false;
  if (!readNumber(p, &y)) return false;
  if (*skipSpaces(p) != '\0') return false;
  if (h > 23 || mi > 59 || dow < 1 || dow > 7 || d < 1 || d > 31 || mo < 1 || mo > 12 || y < 2000 || y > 2099)
    return false;
  out->hour = h;
  out->min = mi;
  out->sec = 0;
  out->dayOfWeek = dow;
  out->dayOfMonth = d;
  out->month = mo;
  out->year = y;
  return true;
}

/*
Parses a single alarm time "H:M" or "HH:MM" into minutes since midnight.
*/
inline bool parseAlarmTime(const char* text, short* minutes) {
  using namespace parsing_detail;
  const char* p = text;
  unsigned long h, mi;
  if (!readNumber(p, &h) || !expect(p, ':') || !readNumber(p, &mi)) return false;
  if (*p != '\0' || h > 23 || mi > 59) return false;
  *minutes = h * 60 + mi;
  return true;
}

/*
Parses one schedule line (alarm times separated by spaces, or "-") into a newly malloc'ed
array terminated by DAILY_SCHEDULE_END_FLAG. *out is always set (an empty day on failure).
Repeated times are kept once (they do not count toward the limit), so the result is strictly
ascending. Returns false if the line had invalid tokens or more than MAX_ALARMS_PER_DAY alarms; valid
alarms found before the problem are kept (invalid tokens are skipped, extra alarms dropped).
Returns false and sets *out to NULL only if memory allocation fails.
*/
inline bool parseDailySchedule(const char* line, short** out) {
  using namespace parsing_detail;
  short times[MAX_ALARMS_PER_DAY];
  byte count = 0;
  bool ok = true;
  const char* p = skipSpaces(line);
  if (!(p[0] == '-' && *skipSpaces(p + 1) == '\0')) {
    while (*p) {
      char token[8];
      byte len = 0;
      bool tooLong = false;
      while (*p && !isSpace(*p)) {
        if (len < sizeof(token) - 1) token[len++] = *p;
        else tooLong = true;
        ++p;
      }
      token[len] = '\0';
      short minutes;
      if (tooLong || !parseAlarmTime(token, &minutes)) {
        ok = false;
      } else if (contains(times, count, minutes)) {
        // repeated time: ringing once is enough, and alarmTick needs strictly ascending entries
      } else if (count >= MAX_ALARMS_PER_DAY) {
        ok = false;
      } else {
        times[count++] = minutes;
      }
      p = skipSpaces(p);
    }
  }
  // keep the list ascending: the alarm logic only ever looks at the next entry
  for (byte i = 1; i < count; ++i) {
    short v = times[i];
    byte j = i;
    for (; j > 0 && times[j - 1] > v; --j) times[j] = times[j - 1];
    times[j] = v;
  }
  short* mem = (short*)malloc(sizeof(short) * (count + 1));
  if (!mem) {
    *out = NULL;
    return false;
  }
  memcpy(mem, times, count * sizeof(short));
  mem[count] = DAILY_SCHEDULE_END_FLAG;
  *out = mem;
  return ok;
}

/*
Parses the whole schedule text, one line per day (Monday first). Always fills all 7 entries:
missing lines become empty days. Returns false if any line was malformed or the text had
an allocation failed; *count is the number of lines read (extra lines beyond 7 are ignored).
Free with freeSchedule().
*/
inline bool parseSchedule(const char* text, short* days[DAYS_PER_WEEK], byte* count) {
  bool ok = true;
  byte n = 0;
  const char* p = text ? text : "";
  while (n < DAYS_PER_WEEK && *p) {
    const char* end = strchr(p, '\n');
    size_t len = end ? (size_t)(end - p) : strlen(p);
    char line[96];
    if (len >= sizeof(line)) {
      len = sizeof(line) - 1;
      ok = false;
    }
    memcpy(line, p, len);
    line[len] = '\0';
    if (!parseDailySchedule(line, &days[n])) ok = false;
    if (!days[n]) {
      // allocation failure: stop, remaining days are filled below
      break;
    }
    ++n;
    p = end ? end + 1 : p + strlen(p);
  }
  if (count) *count = n;
  for (byte i = n; i < DAYS_PER_WEEK; ++i) {
    parseDailySchedule("-", &days[i]);
  }
  return ok;
}

inline void freeSchedule(short* days[DAYS_PER_WEEK]) {
  for (byte i = 0; i < DAYS_PER_WEEK; ++i) {
    free(days[i]);
    days[i] = NULL;
  }
}

/*
Parses the alarm duration in milliseconds. False when empty, non-numeric or above 65535.
*/
inline bool parseDuration(const char* text, unsigned short* millis) {
  using namespace parsing_detail;
  if (!text) return false;
  const char* p = skipSpaces(text);
  unsigned long v;
  if (!readNumber(p, &v)) return false;
  if (*skipSpaces(p) != '\0' || v > 65535UL) return false;
  *millis = (unsigned short)v;
  return true;
}
