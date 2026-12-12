# Arduino Alarm Clock

Arduino firmware that rings a bell on a weekly schedule. Time is kept by a DS1307 RTC, and settings are read from an SD card on boot.

## Hardware

- Arduino board
- DS1307 RTC module (I2C)
- SD card module (SPI) and a small SD card
- 5V relay to drive the bell

| Signal         | Pin |
|----------------|-----|
| Relay          | 2   |
| RTC power      | 7   |
| SD card power  | 8   |
| SD card CS     | 9   |

## Libraries

- `arduino-timer`
- `DFRobot_DS1307`
- `SD`

## SD card files

Put these in the root directory.

### `schedule`

Seven lines, Monday to Sunday. Each line lists that day's alarm times as `H:MM` or `HH:MM`, separated by spaces. Use `-` for a day without alarms.

- Times can be in any order; they are sorted when loaded. A time listed twice rings once.
- Up to 12 alarms per day. Beyond that, the extra times are ignored: the first 12 in the line are kept, not the earliest 12.
- Invalid times are skipped; the rest of the line still loads.
- Missing lines (fewer than 7) are days without alarms.

```
10:00 12:00 13:30
10:30 12:00 13:50
10:00 11:00 15:30
10:00 10:40 12:50
09:00 12:00
-
-
```

### `time` (optional)

Sets the RTC. The format is `hour:minute weekday day.month.year`, where weekday 1 is Monday:

```
13:00 7 11.01.2026
```

The file is deleted after it is read, so the time is set only once.

### `duration` (optional)

Ring duration in milliseconds. The default is 2500.

## Usage

Prepare the SD card, insert it, and upload [project_zero.ino](project_zero.ino). Serial logs are printed at 9600 baud; remove `#define SERIAL_LOGGING` to disable them.

## Running tests

Host-side unit tests cover schedule/time/duration parsing, alarm timing and the bell on/off timing. They need only `g++` and `make` (no board):

```
make test
```

- Tests live in [test/](test/); shared logic is in [parsing.h](parsing.h), [alarm_logic.h](alarm_logic.h) and [ring.h](ring.h).
- Defects found while writing them: [specs/001-automated-test-coverage/defects.md](specs/001-automated-test-coverage/defects.md).
- Things tests cannot check (wiring, relay, SD power, RTC) are in the [hardware smoke checklist](docs/hardware-smoke-checklist.md).
