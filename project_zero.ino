

#include <arduino-timer.h>
#include <time.h>

#include "decl.h"

#define BEEPER_PIN 7

#define SD_POWER_PIN 2
#define SD_FAT_TYPE 1
#define SD_CS_PIN 4
#define SD_CONFIG SdSpiConfig(SD_CS_PIN, DEDICATED_SPI, SD_SCK_MHZ(4))

#define MILI_PER_SEC 1000
#define MINS_PER_DAY 1440
#define BEEP_DURATION_MILLIS 1500
#define DAYS_PER_WEEK 7
#define SECONDS_PER_MIN 60

unsigned char DAY_OF_WEEK;
unsigned short MINUTE;
short *DAILY_SCHELUDE[7], *pNextBeep;

// auto timer = timer_create_default(); // create a timer with default settings
Timer<2> timer;

bool next_minute(void *)
{
    DAY_OF_WEEK = (DAY_OF_WEEK + MINUTE / MINS_PER_DAY) % DAYS_PER_WEEK;
    MINUTE = (MINUTE + 1) % MINS_PER_DAY;
    sprintf(buf, "minute tick. t%d:%d.DOW=%d", MINUTE / 60, MINUTE % 60, DAY_OF_WEEK);
    Serial.println(buf);
    check_schedule();
    
    return true;
}

void beep()
{
    Serial.println("beep");
    digitalWrite(BEEPER_PIN, HIGH);
    timer.in(BEEP_DURATION_MILLIS, [](void *) -> bool
             { digitalWrite(BEEPER_PIN, LOW); return false; });
}

void check_schedule()
{
    Serial.println("check sched");
    if (pNextBeep == NULL)
    {
        pNextBeep = DAILY_SCHELUDE[DAY_OF_WEEK];
        while (*pNextBeep < MINUTE)
            ++pNextBeep;
    }
    if (MINUTE == *pNextBeep)
    {
        beep();
        ++pNextBeep;
    }
}

void setup()
{
    Serial.begin(9600);
    while (!Serial)
    {
        yield();
    }

    DateTime dt;

    Serial.println("Restarting SdCard module");
    pinMode(SD_POWER_PIN, OUTPUT);
    digitalWrite(SD_POWER_PIN, LOW);
    delay(2000);
    digitalWrite(SD_POWER_PIN, HIGH);
    bool timeFileExists;
    {
        SdFat32 sdCard;
        if (!sdCard.begin(SD_CONFIG))
        {
            Serial.println("SdCard fail");
            sdCard.initErrorHalt(&Serial);
            return;
        }

        Serial.println("Reading schedule");
        SdCardReader::readSchedule(DAILY_SCHELUDE);
        timeFileExists = SdCardReader::readDateTime("time", &dt);
        sprintf(buf, "Time preset: %d:%d dof:%d %d.%d.%d", dt.hour, dt.min, dt.dayOfWeek, dt.dayOfMonth, dt.month, dt.year);
        Serial.println(buf);

        if (timeFileExists)
        {
            Serial.println("Remove a time file");
            sdCard.remove("time");
        }

        sdCard.end();
        digitalWrite(SD_POWER_PIN, LOW);
    }

    {
        Serial.println("RTC init");
        DFRobot_DS1307 rtc;
        while (!(rtc.begin()))
        {
            Serial.println("RTC failed");
            delay(3000);
        }

        if (timeFileExists)
        {
            Serial.println("Setup RTC");
            // rtc.stop();
            // Rtc::setTime(&rtc, dt);
            // rtc.start();
        }

        Serial.println("Read RTC");
        dt = Rtc::readTime(&rtc);
        sprintf(buf, "RTC= %d:%d DOW=%d date=%d.%d.%d",
                dt.hour,
                dt.min,
                dt.dayOfWeek,
                dt.dayOfMonth,
                dt.month,
                dt.year);
        Serial.println(buf);
    }

    Serial.println("Init internal clock");
    MINUTE = dt.hour * 60 + dt.min;
    DAY_OF_WEEK = dt.dayOfWeek;

    pinMode(BEEPER_PIN, OUTPUT);
    check_schedule();
    
    Serial.println("Setup a timer");
    timer.every(MILI_PER_SEC * 60l, next_minute);
}

void loop()
{
    timer.tick<void>();
}
