#include "vendor/doctest.h"
#include "Arduino.h"
#include "arduino-timer.h"
#include "ring.h"

static const int PIN = 2;

static void advance(Timer<2>& t, unsigned long ms) {
  shim::clockMillis() += ms;
  t.tick<void>();
}

TEST_CASE("bell turns on immediately and off after the duration") {
  shim::reset();
  Timer<2> timer;
  ringStart<PIN>(timer, 2500);
  REQUIRE(shim::pinLog().size() == 1);
  CHECK(shim::pinLog()[0].pin == PIN);
  CHECK(shim::pinLog()[0].value == HIGH);

  advance(timer, 2499);
  CHECK(shim::pinLog().size() == 1);
  advance(timer, 1);
  REQUIRE(shim::pinLog().size() == 2);
  CHECK(shim::pinLog()[1].value == LOW);
  CHECK(shim::pinLog()[1].at - shim::pinLog()[0].at == 2500);

  advance(timer, 10000);  // one-shot: no further writes
  CHECK(shim::pinLog().size() == 2);
}

TEST_CASE("custom duration is respected") {
  shim::reset();
  Timer<2> timer;
  ringStart<PIN>(timer, 100);
  advance(timer, 100);
  REQUIRE(shim::pinLog().size() == 2);
  CHECK(shim::pinLog()[1].value == LOW);
}

TEST_CASE("overlapping ring: each ring turns the pin off after its own duration (pinned)") {
  shim::reset();
  Timer<2> timer;
  ringStart<PIN>(timer, 1000);
  advance(timer, 500);
  ringStart<PIN>(timer, 1000);  // second alarm while the first is still on
  advance(timer, 500);          // first expires: pin goes LOW although second is still ringing
  CHECK(shim::pinLog().back().value == LOW);
  advance(timer, 500);
  CHECK(shim::pinLog().size() == 4);
  CHECK(shim::pinLog().back().value == LOW);
}
