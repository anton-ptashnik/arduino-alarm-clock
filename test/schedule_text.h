#pragma once
// Test helper: builds a week from schedule text in memory, the way SdCardReader::readSchedule
// does from the file (one parseDailySchedule call per line, then fillEmptyDays).

#include <string.h>
#include "parsing.h"

/*
Parses the whole schedule text, one line per day (Monday first). Always fills all 7 entries:
missing lines become empty days. Returns false if any line was malformed or too long;
*count is the number of lines read (extra lines beyond 7 are ignored).
*/
inline bool parseSchedule(const char* text, DaySchedule days[DAYS_PER_WEEK], byte* count) {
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
    if (!parseDailySchedule(line, days[n])) ok = false;
    ++n;
    p = end ? end + 1 : p + strlen(p);
  }
  if (count) *count = n;
  fillEmptyDays(days, n);
  return ok;
}
