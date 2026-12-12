#pragma once

#include <string.h>
#include <SD.h>
#include <DFRobot_DS1307.h>
#include "logging.h"
#include "parsing.h"

#define BUF_SIZE 100

char buf[BUF_SIZE];

namespace SdCardReader {
bool readDateTime(const char* filename, DateTime*);
bool readSchedule(const char* filename, short* weekly[7]);
bool readAlarmDurationMillis(unsigned short* millis);
}

namespace Rtc {
void readTime(DFRobot_DS1307*, DateTime*);
void setTime(DFRobot_DS1307*, const DateTime*);
}

/*
Reads datetime from SdCard file "time"
Format: hr:min DOW day.month.year
Returns false if the file is missing or malformed.
*/
bool SdCardReader::readDateTime(const char* filename, DateTime* dt_ptr) {
  File file = SD.open(filename);
  if (!file) {
    file.close();
    return false;
  }
  int n = file.read(buf, BUF_SIZE - 1);
  file.close();
  if (n <= 0) return false;
  buf[n] = '\0';
  return parseDateTime(buf, dt_ptr);
}

/**
 * Reads schedule from a file
 * Each line represents a schedule for one day, line position corresponds to a week day number.
 * Missing lines become empty days, so all 7 entries are always set.
 */
bool SdCardReader::readSchedule(const char* filename, short* pDailySchedule[DAYS_PER_WEEK]) {
  File file = SD.open(filename);
  byte dowIndex = 0;
  bool ok = true;
  if (!file) {
    LOG("No sched file");
    ok = false;
  } else {
    for (; file.available() && dowIndex < DAYS_PER_WEEK; ++dowIndex) {
      size_t n = file.readBytesUntil('\n', buf, BUF_SIZE - 1);
      buf[n] = '\0';
      LOG(buf);
      if (!parseDailySchedule(buf, &pDailySchedule[dowIndex])) ok = false;
    }
  }
  file.close();
  for (; dowIndex < DAYS_PER_WEEK; ++dowIndex) {
    parseDailySchedule("-", &pDailySchedule[dowIndex]);
  }
  return ok;
}

bool SdCardReader::readAlarmDurationMillis(unsigned short* millis) {
  File file = SD.open("duration");
  if (!file) {
    file.close();
    return false;
  }
  size_t n = file.readBytesUntil('\n', buf, BUF_SIZE - 1);
  file.close();
  buf[n] = '\0';
  return parseDuration(buf, millis);
}

void Rtc::readTime(DFRobot_DS1307* rtc, DateTime* dt) {
  uint16_t getTimeBuff[7];
  rtc->getTime(getTimeBuff);

  /**
   *  Get the time from rtc module and convert it to uint16_t
   *  getTimeBuff Array for buffering the obtained time, uint16_t *
   *    getTimeBuff[0] for eSEC type, range: 00-59
   *    getTimeBuff[1] for eMIN type, range: 00-59
   *    getTimeBuff[2] for eHR type, range: 00-23
   *    getTimeBuff[3] for eDOW type, range: 01-07
   *    getTimeBuff[4] for eDATE type, range: 01-31
   *    getTimeBuff[5] for eMTH type, range: 01-12
   *    getTimeBuff[6] for eYR type, range: 2000-2099
   */
  dt->dayOfWeek = getTimeBuff[DFRobot_DS1307::eDOW];
  dt->hour = getTimeBuff[DFRobot_DS1307::eHR];
  dt->min = getTimeBuff[DFRobot_DS1307::eMIN];
  dt->sec = getTimeBuff[DFRobot_DS1307::eSEC];
  dt->dayOfMonth = getTimeBuff[DFRobot_DS1307::eDATE];
  dt->month = getTimeBuff[DFRobot_DS1307::eMTH];
  dt->year = getTimeBuff[DFRobot_DS1307::eYR];
}

void Rtc::setTime(DFRobot_DS1307* rtc, const DateTime* dt) {
  uint16_t setTimeBuff[7];

  setTimeBuff[DFRobot_DS1307::eSEC] = 0;
  setTimeBuff[DFRobot_DS1307::eHR] = dt->hour;
  setTimeBuff[DFRobot_DS1307::eMIN] = dt->min;
  setTimeBuff[DFRobot_DS1307::eDOW] = dt->dayOfWeek;
  setTimeBuff[DFRobot_DS1307::eDATE] = dt->dayOfMonth;
  setTimeBuff[DFRobot_DS1307::eMTH] = dt->month;
  setTimeBuff[DFRobot_DS1307::eYR] = dt->year;
  rtc->setTime(setTimeBuff);
}
