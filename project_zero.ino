#include <arduino-timer.h>

#define SERIAL_LOGGING
#include "logging.h"
#include "decl.h"
#include "alarm_logic.h"
#include "ring.h"

#define SD_POWER_PIN 8
#define SD_CS_PIN 9
#define ALARM_PIN 2
#define RTC_POWER_PIN 7

unsigned short ALARM_DURATION_MILLIS;
DaySchedule DAILY_SCHELUDE[DAYS_PER_WEEK];
AlarmState alarmState;

Timer<2> timer;

bool onNextMinute(void *) {
  bool ring = alarmTick(&alarmState);
  LOG("Tick. Time=%d:%d day=%d", alarmState.minute / 60, alarmState.minute % 60, alarmState.dayOfWeek + 1);
  if (ring) {
    LOG("beep");
    ringStart<ALARM_PIN>(timer, ALARM_DURATION_MILLIS);
  }
  return true;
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
  bool scheduleReadOk = SdCardReader::readSchedule("schedule", DAILY_SCHELUDE);
  if (!scheduleReadOk) {
    LOG("Schedule file has issues, ignoring");
  }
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

  alarmInit(&alarmState, DAILY_SCHELUDE, dt.dayOfWeek - 1, dt.hour * (unsigned short)60 + dt.min);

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
