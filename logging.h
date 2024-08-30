#pragma once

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
