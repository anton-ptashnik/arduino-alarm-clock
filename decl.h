#pragma once

#include <SdFat.h>
#include <SdFatConfig.h>
#include <string.h>
#include <DFRobot_DS1307.h>

#define BUF_SIZE 100
#define MILLIS_PER_SEC 1000
#define MINS_PER_DAY (24*60)
#define DAYS_PER_WEEK 7
#define SECONDS_PER_MIN 60
#define DAILY_SCHEDULE_END_FLAG (-1)

struct DateTime {
    int hour, min, dayOfWeek, dayOfMonth, month, year;
};

char buf[BUF_SIZE];

namespace SdCardReader {
    bool readDateTime(const char*, DateTime*);
    bool readSchedule(short* weekly[7]);

    // void showCardInfo(SdFat32* sd) {
    //     Serial.print("\nCard type: ");
    //     switch( sd->card()->type()) {
    //         case SD_CARD_TYPE_SD1:
    //         Serial.println("SD1");
    //         break;
    //         case SD_CARD_TYPE_SD2:
    //         Serial.println("SD2");
    //         break;
    //         case SD_CARD_TYPE_SDHC:
    //         Serial.println("SDHC");
    //         break;
    //         default:
    //         Serial.println("Unknown");
    //     }
    // }
}

namespace Rtc {
    DateTime readTime(DFRobot_DS1307*);
    void setTime(DFRobot_DS1307*, DateTime);
}

/*
Reads datetime from SdCard file "time"
Format: hr:min DOW day.month.year
*/
bool SdCardReader::readDateTime(const char* filename, DateTime* dt_ptr) {
    File32 file;
    if (!file.open(filename, FILE_READ)) {
        file.close();
        return false;
    }
    int n = file.fgets(buf, BUF_SIZE);
    Serial.println(buf);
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

void parseAlarmTime(char* buf, int* h, int* min) {
    char *quotPtr = strchr(buf, ':');
     *quotPtr = '\0';
    *h = atoi(buf);
    *min = atoi(quotPtr+1);
}

/**
 * Reads schedule from a file
 * Each line represents a schedule for one day, line position corresponds to a week day number 
 */
bool SdCardReader::readSchedule(short* pDailySchedule[DAYS_PER_WEEK]) {
    File32 file;
    if (!file.open("schedule", FILE_READ)) {
        Serial.println("Fail to read a schedule file");
        file.close();
        return false;
    }
    int alarmsCount, hr, min;
    short scheduleBuf[40];
    for (int dowIndex=0; file.available() && dowIndex < DAYS_PER_WEEK; ++dowIndex) {
        int n = file.fgets(buf, BUF_SIZE);
        Serial.println(buf);
        
        alarmsCount = 0;
        if (strcmp(buf, "-") != 0) {
          for(char* token = strtok(buf, " "); token; token = strtok(NULL, " ")) {
              parseAlarmTime(token, &hr, &min);
              scheduleBuf[alarmsCount++] = hr*60+min;
          }
        }
        short* mem = (short*) malloc(sizeof(short)*(alarmsCount+1));
        mem[alarmsCount] = DAILY_SCHEDULE_END_FLAG; // mark last daily alarm
        memcpy(mem, scheduleBuf, alarmsCount*sizeof(short));
        pDailySchedule[dowIndex] = mem;
    }
    file.close();
}

DateTime Rtc::readTime(DFRobot_DS1307* rtc) {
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
    DateTime dt;
    dt.dayOfWeek = getTimeBuff[DFRobot_DS1307::eDOW] - 1;
    dt.hour = getTimeBuff[DFRobot_DS1307::eHR];
    dt.min = getTimeBuff[DFRobot_DS1307::eMIN];
    dt.dayOfMonth = getTimeBuff[DFRobot_DS1307::eDATE];
    dt.month = getTimeBuff[DFRobot_DS1307::eMTH];
    dt.year = getTimeBuff[DFRobot_DS1307::eYR];
    return dt;
}

void Rtc::setTime(DFRobot_DS1307* rtc, DateTime dt) {
    uint16_t setTimeBuff[7];
    
    setTimeBuff[DFRobot_DS1307::eSEC] = 0;
    setTimeBuff[DFRobot_DS1307::eHR] = dt.hour;
    setTimeBuff[DFRobot_DS1307::eMIN] = dt.min;
    setTimeBuff[DFRobot_DS1307::eDOW] = dt.dayOfWeek + 1;
    setTimeBuff[DFRobot_DS1307::eDATE] = dt.dayOfMonth;
    setTimeBuff[DFRobot_DS1307::eMTH] = dt.month;
    setTimeBuff[DFRobot_DS1307::eYR] = dt.year;
    rtc->setTime(setTimeBuff);
}
