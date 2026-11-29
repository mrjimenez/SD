// Minimal host-side stand-in for the Arduino core, just enough for the SD library.
#ifndef Arduino_h
#define Arduino_h

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

typedef uint8_t byte;
typedef bool boolean;
#define DEC 10
#define HEX 16

#define SS 10
#define MOSI 11
#define MISO 12
#define SCK 13

#include "Stream.h"

class String {
    const char *s_;
  public:
    String(const char *s = "") : s_(s) {}
    const char *c_str() const { return s_; }
};

class HostSerial : public Print {
  public:
    using Print::write;
    size_t write(uint8_t) override { return 1; }
};
extern HostSerial Serial;

#endif
