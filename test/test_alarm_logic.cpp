#include "vendor/doctest.h"
#include <string>
#include <vector>
#include "Arduino.h"
#include "alarm_logic.h"
#include "schedule_text.h"

static const char* README_SCHEDULE =
    "10:00 12:00 13:30\n10:30 12:00 13:50\n10:00 11:00 15:30\n10:00 10:40 12:50\n09:00 12:00\n-\n-\n";

struct Sim {
  DaySchedule days[7];
  AlarmState st;
  explicit Sim(const std::string& text, byte dow, unsigned minute) {
    byte n;
    parseSchedule(text.c_str(), days, &n);
    alarmInit(&st, days, dow, minute);
  }
  // Ticks `minutes` times; returns absolute ring times as dow*1440+minute (dow/minute after the tick).
  std::vector<int> run(int minutes) {
    std::vector<int> rings;
    for (int i = 0; i < minutes; ++i)
      if (alarmTick(&st)) rings.push_back(st.dayOfWeek * MINS_PER_DAY + st.minute);
    return rings;
  }
};

TEST_CASE("full week from Monday 00:00 rings exactly the scheduled minutes") {
  Sim sim(README_SCHEDULE, 0, 0);
  std::vector<int> expected;
  int hm[5][3] = {{600, 720, 810}, {630, 720, 830}, {600, 660, 930}, {600, 640, 770}, {540, 720, -1}};
  for (int d = 0; d < 5; ++d)
    for (int i = 0; i < 3 && hm[d][i] >= 0; ++i) expected.push_back(d * MINS_PER_DAY + hm[d][i]);
  // 7*1440 - 1 ticks cover Monday 00:01 .. Sunday 23:59
  CHECK(sim.run(7 * MINS_PER_DAY - 1) == expected);
}

TEST_CASE("two consecutive weeks repeat the pattern") {
  Sim sim(README_SCHEDULE, 0, 0);
  auto a = sim.run(7 * MINS_PER_DAY);  // ends at Monday 00:00 of the next week
  auto b = sim.run(7 * MINS_PER_DAY);
  CHECK(a.size() == 14);
  CHECK(b == a);
}

TEST_CASE("start mid-day skips earlier alarms") {
  Sim sim("10:00 12:00 13:30\n", 0, 11 * 60);
  CHECK(sim.run(MINS_PER_DAY - 11 * 60) == std::vector<int>{720, 810});
}

TEST_CASE("start exactly on a scheduled minute does not get stuck") {
  Sim sim("10:00 12:00\n", 0, 10 * 60);
  CHECK(sim.run(MINS_PER_DAY) == std::vector<int>{720});
}

TEST_CASE("start at 23:59 rolls over to the next day") {
  Sim sim("10:00 23:59\n00:00 08:00\n", 0, 23 * 60 + 59);
  CHECK(sim.run(MINS_PER_DAY) == std::vector<int>{MINS_PER_DAY + 0, MINS_PER_DAY + 480});
}

TEST_CASE("alarm at 00:00 rings on the day change") {
  Sim sim("-\n00:00\n", 0, 12 * 60);
  CHECK(sim.run(MINS_PER_DAY) == std::vector<int>{MINS_PER_DAY});
}

TEST_CASE("start on an empty day never rings that day") {
  Sim sim("-\n10:00\n", 0, 5 * 60);
  CHECK(sim.run(MINS_PER_DAY - 5 * 60).empty());
}

TEST_CASE("Sunday to Monday rollover applies Monday's list") {
  Sim sim("07:00\n-\n-\n-\n-\n-\n23:30\n", 6, 23 * 60);
  // Sunday 23:30, then Monday 07:00 (dow resets to 0)
  CHECK(sim.run(MINS_PER_DAY) == std::vector<int>{6 * MINS_PER_DAY + 23 * 60 + 30, 7 * 60});
}

TEST_CASE("day with all alarms already passed does not ring until the next day") {
  Sim sim("06:00 07:00\n08:00\n", 0, 12 * 60);
  CHECK(sim.run(MINS_PER_DAY - 12 * 60).empty());
}

TEST_CASE("invalid start day of week is clamped, not out of bounds") {
  Sim sim("10:00\n", 200, 0);  // would be index 200 % 7 = 4 (empty day)
  CHECK(sim.st.dayOfWeek < 7);
  CHECK(sim.run(10).empty());
}

TEST_CASE("non-ascending schedule line is sorted, so no alarm is skipped") {
  Sim sim("12:00 10:00 14:00\n", 0, 0);
  CHECK(sim.run(MINS_PER_DAY - 1) == std::vector<int>{600, 720, 840});
}

TEST_CASE("day over the alarm limit rings its 12 kept alarms, then the next day as normal") {
  Sim sim("00:00 01:00 02:00 03:00 04:00 05:00 06:00 07:00 08:00 09:00 10:00 11:00 12:00 13:00\n"
          "07:30\n",
          6, MINS_PER_DAY - 1);  // start Sunday 23:59 so Monday 00:00 is still ahead
  std::vector<int> expected;
  for (int h = 0; h < 12; ++h) expected.push_back(h * 60);  // 12:00 and 13:00 were dropped
  expected.push_back(MINS_PER_DAY + 7 * 60 + 30);
  CHECK(sim.run(2 * MINS_PER_DAY) == expected);
}

TEST_CASE("repeated time in a schedule line does not block later alarms") {
  Sim sim("10:00 10:00 12:00\n", 0, 0);
  CHECK(sim.run(MINS_PER_DAY - 1) == std::vector<int>{600, 720});
}
