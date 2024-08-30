#include <arduino-timer.h>

#define SERIAL_LOGGING
#include "logging.h"
#include "decl.h"

#define SD_POWER_PIN 8
#define SD_CS_PIN 9
#define ALARM_PIN 2
#define RTC_POWER_PIN 7

unsigned short DAY_OF_WEEK, MINUTE, ALARM_DURATION_MILLIS;
short *DAILY_SCHELUDE[DAYS_PER_WEEK], *pNextBeep;

Timer<2> timer;

bool onNextMinute(void *) {
  DAY_OF_WEEK = (DAY_OF_WEEK + (MINUTE + 1) / MINS_PER_DAY) % DAYS_PER_WEEK;
  MINUTE = (MINUTE + 1) % MINS_PER_DAY;
  if (MINUTE == 0) pNextBeep = DAILY_SCHELUDE[DAY_OF_WEEK];

  LOG("Tick. Time=%d:%d day=%d", MINUTE / 60, MINUTE % 60, DAY_OF_WEEK+1);
  checkSchedule();

  return true;
}

void beep() {
  LOG("beep");
  digitalWrite(ALARM_PIN, HIGH);
  timer.in(ALARM_DURATION_MILLIS, [](void *) -> bool {
    digitalWrite(ALARM_PIN, LOW);
    return false;
  });
}

void checkSchedule() {
  if (MINUTE == *pNextBeep) {
    beep();
    ++pNextBeep;
  }
}

void setup() {
  LOG_INIT();

  LOG("Read sched");
  pinMode(SD_POWER_PIN, OUTPUT);
  digitalWrite(SD_POWER_PIN, LOW);
  delay(2000);
  digitalWrite(SD_POWER_PIN, HIGH);
  if (!SD.begin(SD_CS_PIN)) {
    LOG("SdCard fail");
    return;
  }
  DateTime dt;
  SdCardReader::readSchedule("schedule", DAILY_SCHELUDE);
  bool timeFileExists = SdCardReader::readDateTime("time", &dt);
  if (timeFileExists) {
    SD.remove("time");
  }
  if (!SdCardReader::readAlarmDurationMillis(&ALARM_DURATION_MILLIS)) {
    ALARM_DURATION_MILLIS = DEFAULT_ALARM_DURATION_MILLIS;
  }
  LOG("Alarm duration=%hu", ALARM_DURATION_MILLIS);
  SD.end();
  digitalWrite(SD_POWER_PIN, LOW);

  pinMode(RTC_POWER_PIN, OUTPUT);
  digitalWrite(RTC_POWER_PIN, HIGH);
  DFRobot_DS1307 rtc;
  while (!(rtc.begin())) {
    LOG("RTC failed");
    delay(3000);
  }
  if (timeFileExists) {
    LOG("Setup RTC=%d:%d day=%d %d.%d.%d", dt.hour, dt.min, dt.dayOfWeek, dt.dayOfMonth, dt.month, dt.year);
    rtc.stop();
    Rtc::setTime(&rtc, &dt);
    rtc.start();
  }

  Rtc::readTime(&rtc, &dt);
  LOG("Read RTC=%d:%d:%d day=%d %d.%d.%d",
          dt.hour,
          dt.min,
          dt.sec,
          dt.dayOfWeek,
          dt.dayOfMonth,
          dt.month,
          dt.year);

  MINUTE = dt.hour * (unsigned short)60 + dt.min;
  DAY_OF_WEEK = dt.dayOfWeek - 1;

  pNextBeep = DAILY_SCHELUDE[DAY_OF_WEEK];
  while (*pNextBeep < MINUTE && *pNextBeep != DAILY_SCHEDULE_END_FLAG) {
    ++pNextBeep;
  }

  pinMode(ALARM_PIN, OUTPUT);

  // wait until for the next min to schedule a timer on an edge of a minute 
  LOG("Wait for a next min");
  delay(60000 - (dt.sec*1000u));
  onNextMinute(NULL);

  LOG("Timer setup");
  timer.every(MILLIS_PER_SEC * 60u, onNextMinute);
}

void loop() {
  timer.tick<void>();
}
