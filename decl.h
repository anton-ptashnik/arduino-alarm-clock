#pragma once

#include <string.h>
#include <SD.h>
#include <DFRobot_DS1307.h>

#define BUF_SIZE 100
#define MILLIS_PER_SEC 1000
#define MINS_PER_DAY (24 * 60)
#define DAYS_PER_WEEK 7
#define SECONDS_PER_MIN 60
#define DAILY_SCHEDULE_END_FLAG (-1)
#define MAX_ALARMS_PER_DAY 12
#define DEFAULT_ALARM_DURATION_MILLIS 2500

#define SERIAL_LOGGING

#ifdef SERIAL_LOGGING
#define LOG_INIT(...) \
  Serial.begin(9600); \
  while (!Serial) yield()
#define LOG(...) \
  sprintf(buf, __VA_ARGS__); \
  Serial.println(buf)
#else
#define LOG_INIT(...)
#define LOG(...)
#endif

char buf[BUF_SIZE];

struct DateTime {
  unsigned char hour, min, sec, dayOfWeek, dayOfMonth, month;
  unsigned short year;
};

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
*/
bool SdCardReader::readDateTime(const char* filename, DateTime* dt_ptr) {
  File file = SD.open(filename);
  if (!file) {
    file.close();
    return false;
  }
  file.read(buf, BUF_SIZE);
  file.close();

  char* token = strtok(buf, ":");
  dt_ptr->hour = atoi(token);

  token = strtok(nullptr, " ");
  dt_ptr->min = atoi(token);

  token = strtok(nullptr, " ");
  dt_ptr->dayOfWeek = atoi(token);

  token = strtok(nullptr, ".");
  dt_ptr->dayOfMonth = atoi(token);

  token = strtok(nullptr, ".");
  dt_ptr->month = atoi(token);

  token = strtok(nullptr, ".");
  dt_ptr->year = atoi(token);
  return true;
}

void parseAlarmTime(const char* buf, unsigned char* h, unsigned char* min) {
  char* quotPtr = strchr(buf, ':');
  *quotPtr = '\0';
  *h = atoi(buf);
  *min = atoi(quotPtr + 1);
}

/**
 * Reads schedule from a file
 * Each line represents a schedule for one day, line position corresponds to a week day number 
 */
bool SdCardReader::readSchedule(const char* filename, short* pDailySchedule[DAYS_PER_WEEK]) {
  File file = SD.open(filename);
  if (!file) {
    LOG("No sched file");
    file.close();
    return false;
  }
  unsigned char alarmsCount, hr, min;
  short scheduleBuf[MAX_ALARMS_PER_DAY];
  for (unsigned char dowIndex = 0; file.available() && dowIndex < DAYS_PER_WEEK; ++dowIndex) {
    file.readBytesUntil('\n', buf, BUF_SIZE);
    LOG(buf);

    alarmsCount = 0;
    if (strcmp(buf, "-") != 0) {
      for (char* token = strtok(buf, " "); token; token = strtok(NULL, " ")) {
        parseAlarmTime(token, &hr, &min);
        scheduleBuf[alarmsCount++] = hr * (unsigned short)60 + min;
      }
    }
    short* mem = (short*)malloc(sizeof(short) * (alarmsCount + 1));
    mem[alarmsCount] = DAILY_SCHEDULE_END_FLAG;  // mark last daily alarm
    memcpy(mem, scheduleBuf, alarmsCount * sizeof(short));
    pDailySchedule[dowIndex] = mem;
  }
  file.close();
}

bool SdCardReader::readAlarmDurationMillis(unsigned short* millis) {
  File file = SD.open("duration");
  if (!file || file.readBytesUntil("\n", buf, BUF_SIZE) == 0) {
    file.close();
    return false;
  }

  *millis = atoi(buf);
  file.close();
  return true;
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
