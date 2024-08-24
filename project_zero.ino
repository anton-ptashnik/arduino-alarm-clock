#include <arduino-timer.h>

#include "decl.h"

#define ALARM_PIN 7
#define SD_POWER_PIN 2
#define SD_CS_PIN 4

unsigned short DAY_OF_WEEK, MINUTE, ALARM_DURATION_MILLIS;
short *DAILY_SCHELUDE[DAYS_PER_WEEK], *pNextBeep;

Timer<2> timer;

bool onNextMinute(void *) {
  DAY_OF_WEEK = (DAY_OF_WEEK + (MINUTE + 1) / MINS_PER_DAY) % DAYS_PER_WEEK;
  MINUTE = (MINUTE + 1) % MINS_PER_DAY;
  if (MINUTE == 0) pNextBeep = DAILY_SCHELUDE[DAY_OF_WEEK];
  checkSchedule();

  return true;
}

void beep() {
  Serial.println("beep");
  digitalWrite(ALARM_PIN, HIGH);
  timer.in(ALARM_DURATION_MILLIS, [](void *) -> bool {
    digitalWrite(ALARM_PIN, LOW);
    return false;
  });
}

void checkSchedule() {
  sprintf(buf, "Check schedule. Time now: %d:%d, DOW=%d", MINUTE / 60, MINUTE % 60, DAY_OF_WEEK);
  Serial.println(buf);

  if (MINUTE == *pNextBeep) {
    beep();
    ++pNextBeep;
  }
}

void setup() {
  Serial.begin(9600);
  while (!Serial) {
    yield();
  }

  Serial.println("Reading schedule");
  pinMode(SD_POWER_PIN, OUTPUT);
  digitalWrite(SD_POWER_PIN, LOW);
  delay(2000);
  digitalWrite(SD_POWER_PIN, HIGH);
  if (!SD.begin(SD_CS_PIN)) {
    Serial.println("SdCard fail");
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
  sprintf(buf, "Alarm duration: %hu millis", ALARM_DURATION_MILLIS);
  Serial.println(buf);
  SD.end();
  digitalWrite(SD_POWER_PIN, LOW);

  Serial.println("RTC init");
  DFRobot_DS1307 rtc;
  while (!(rtc.begin())) {
    Serial.println("RTC failed");
    delay(3000);
  }
  if (timeFileExists) {
    sprintf(buf, "Setup RTC: %d:%d weekday:%d %d.%d.%d", dt.hour, dt.min, dt.dayOfWeek, dt.dayOfMonth, dt.month, dt.year);
    Serial.println(buf);
    rtc.stop();
    Rtc::setTime(&rtc, &dt);
    rtc.start();
  }

  Serial.println("Reading RTC");
  Rtc::readTime(&rtc, &dt);
  sprintf(buf, "RTC=%d:%d DOW=%d date=%d.%d.%d",
          dt.hour,
          dt.min,
          dt.dayOfWeek,
          dt.dayOfMonth,
          dt.month,
          dt.year);
  Serial.println(buf);

  Serial.println("Init internal clock");
  MINUTE = dt.hour * 60 + dt.min;
  DAY_OF_WEEK = dt.dayOfWeek;

  pNextBeep = DAILY_SCHELUDE[DAY_OF_WEEK];
  while (*pNextBeep < MINUTE && *pNextBeep != DAILY_SCHEDULE_END_FLAG) {
    ++pNextBeep;
  }

  pinMode(ALARM_PIN, OUTPUT);
  checkSchedule();

  Serial.println("Setup a timer");
  timer.every(MILLIS_PER_SEC * 60u, onNextMinute);
}

void loop() {
  timer.tick<void>();
}
