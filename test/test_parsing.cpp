#include "vendor/doctest.h"
#include <string>
#include <vector>
#include "Arduino.h"
#include "parsing.h"
#include "schedule_text.h"

static const char* README_SCHEDULE =
    "10:00 12:00 13:30\n"
    "10:30 12:00 13:50\n"
    "10:00 11:00 15:30\n"
    "10:00 10:40 12:50\n"
    "09:00 12:00\n"
    "-\n"
    "-\n";

static std::vector<int> day(const short* d) {
  std::vector<int> v;
  for (; *d != DAILY_SCHEDULE_END_FLAG; ++d) v.push_back(*d);
  return v;
}

struct Week {
  DaySchedule days[7];
  byte count = 0;
  bool ok = false;
  explicit Week(const std::string& text) {
    memset(days, 0x11, sizeof(days));  // junk, no end flags: the parser must fill every day
    ok = parseSchedule(text.c_str(), days, &count);
  }
};

TEST_CASE("schedule: README example") {
  Week w(README_SCHEDULE);
  CHECK(w.ok);
  CHECK(w.count == 7);
  CHECK(day(w.days[0]) == std::vector<int>{600, 720, 810});
  CHECK(day(w.days[1]) == std::vector<int>{630, 720, 830});
  CHECK(day(w.days[2]) == std::vector<int>{600, 660, 930});
  CHECK(day(w.days[3]) == std::vector<int>{600, 640, 770});
  CHECK(day(w.days[4]) == std::vector<int>{540, 720});
  CHECK(day(w.days[5]).empty());
  CHECK(day(w.days[6]).empty());
}

TEST_CASE("schedule: exactly 12 alarms are all kept") {
  Week w("00:00 01:00 02:00 03:00 04:00 05:00 06:00 07:00 08:00 09:00 10:00 23:59\n");
  CHECK(w.ok);
  CHECK(day(w.days[0]).size() == 12);
  CHECK(day(w.days[0]).back() == 23 * 60 + 59);
}

TEST_CASE("schedule: more than 12 alarms are capped and reported") {
  Week w("00:00 01:00 02:00 03:00 04:00 05:00 06:00 07:00 08:00 09:00 10:00 11:00 12:00 13:00\n");
  CHECK_FALSE(w.ok);
  CHECK(day(w.days[0]).size() == 12);
}

TEST_CASE("schedule: over the limit, the first 12 in the line are kept, not the earliest 12") {
  // 13 times, the earliest (00:00) is written last: it is the one dropped
  Week w("12:00 01:00 02:00 03:00 04:00 05:00 06:00 07:00 08:00 09:00 10:00 11:00 00:00\n");
  CHECK_FALSE(w.ok);
  CHECK(day(w.days[0]) == std::vector<int>{60, 120, 180, 240, 300, 360, 420, 480, 540, 600, 660, 720});
}

TEST_CASE("schedule: fewer than 7 lines leaves empty days") {
  Week w("10:00\n11:00\n");
  CHECK(w.ok);
  CHECK(w.count == 2);
  CHECK(day(w.days[1]) == std::vector<int>{660});
  for (int i = 2; i < 7; ++i) CHECK(day(w.days[i]).empty());
}

TEST_CASE("schedule: empty text gives 7 empty days") {
  Week w("");
  CHECK(w.count == 0);
  for (int i = 0; i < 7; ++i) CHECK(day(w.days[i]).empty());
}

TEST_CASE("schedule: CRLF endings, trailing spaces and empty lines") {
  Week w("10:00 11:00\r\n-\r\n\n09:15   \n  -  \n");
  CHECK(w.ok);
  CHECK(day(w.days[0]) == std::vector<int>{600, 660});
  CHECK(day(w.days[1]).empty());  // "-\r"
  CHECK(day(w.days[2]).empty());  // empty line
  CHECK(day(w.days[3]) == std::vector<int>{555});
  CHECK(day(w.days[4]).empty());
}

TEST_CASE("schedule: invalid times are rejected, valid ones kept") {
  Week w("25:00 10:00\n10:60\nabc\n10:\n:30\n10:00:00\n1000\n");
  CHECK_FALSE(w.ok);
  CHECK(day(w.days[0]) == std::vector<int>{600});
  for (int i = 1; i < 7; ++i) CHECK(day(w.days[i]).empty());
}

TEST_CASE("schedule: '-' followed by shorter and longer lines") {
  Week w("-\n10:00\n-\n10:00 11:00 12:00 13:00\n-\n9:05\n-\n");
  CHECK(w.ok);
  CHECK(day(w.days[0]).empty());
  CHECK(day(w.days[1]) == std::vector<int>{600});
  CHECK(day(w.days[3]).size() == 4);
  CHECK(day(w.days[5]) == std::vector<int>{545});
}

TEST_CASE("schedule: overlong line does not overflow") {
  std::string long_line(500, '1');
  Week w(long_line + "\n10:00\n");
  CHECK_FALSE(w.ok);
  CHECK(day(w.days[1]) == std::vector<int>{600});
}

TEST_CASE("datetime: README example") {
  DateTime dt;
  REQUIRE(parseDateTime("13:00 7 11.01.2026", &dt));
  CHECK(dt.hour == 13);
  CHECK(dt.min == 0);
  CHECK(dt.dayOfWeek == 7);
  CHECK(dt.dayOfMonth == 11);
  CHECK(dt.month == 1);
  CHECK(dt.year == 2026);
}

TEST_CASE("datetime: boundaries and trailing newline") {
  DateTime dt;
  CHECK(parseDateTime("0:00 1 1.1.2000\r\n", &dt));
  CHECK(dt.hour == 0);
  CHECK(dt.min == 0);
  CHECK(parseDateTime("23:59 7 31.12.2099\n", &dt));
  CHECK(dt.hour == 23);
  CHECK(dt.min == 59);
}

TEST_CASE("datetime: invalid input is rejected") {
  DateTime dt;
  const char* bad[] = {"",           "25:99 1 1.1.2026", "24:00 1 1.1.2026", "12:60 1 1.1.2026",
                       "12:00 0 1.1.2026", "12:00 8 1.1.2026", "12:00 1 0.1.2026", "12:00 1 32.1.2026",
                       "12:00 1 1.0.2026", "12:00 1 1.13.2026", "12:00 1 1.1.1999", "ab:cd 1 1.1.2026",
                       "12:00", "12:00 1", "12:00 1 1.1", "12:00 1 1.1.2026 extra", "12-00 1 1.1.2026"};
  for (const char* s : bad) {
    CAPTURE(s);
    CHECK_FALSE(parseDateTime(s, &dt));
  }
  CHECK_FALSE(parseDateTime(nullptr, &dt));
}

TEST_CASE("duration: valid values") {
  unsigned short ms = 0;
  CHECK(parseDuration("1500", &ms));
  CHECK(ms == 1500);
  CHECK(parseDuration(" 65535\r\n", &ms));
  CHECK(ms == 65535);
  CHECK(parseDuration("0", &ms));
  CHECK(ms == 0);
}

TEST_CASE("duration: empty, non-numeric and too large are rejected") {
  unsigned short ms = 42;
  CHECK_FALSE(parseDuration("", &ms));
  CHECK_FALSE(parseDuration("\n", &ms));
  CHECK_FALSE(parseDuration("abc", &ms));
  CHECK_FALSE(parseDuration("12x", &ms));
  CHECK_FALSE(parseDuration("-5", &ms));
  CHECK_FALSE(parseDuration("65536", &ms));
  CHECK_FALSE(parseDuration("99999999", &ms));
  CHECK_FALSE(parseDuration(nullptr, &ms));
  CHECK(ms == 42);  // untouched on failure
  CHECK(DEFAULT_ALARM_DURATION_MILLIS == 2500);
}

TEST_CASE("schedule: non-ascending line is sorted") {
  Week w("12:00 10:00 11:00\n");
  CHECK(day(w.days[0]) == std::vector<int>{600, 660, 720});
}

TEST_CASE("schedule: repeated times are kept once and do not use up the limit") {
  Week w("10:00 10:00 12:00 9:00 09:00\n"
         "00:00 01:00 02:00 03:00 04:00 05:00 06:00 07:00 08:00 09:00 10:00 23:59 23:59\n");
  CHECK(w.ok);
  CHECK(day(w.days[0]) == std::vector<int>{540, 600, 720});
  CHECK(day(w.days[1]).size() == 12);
}
