// Minimal host-side Stream.
#ifndef Stream_h
#define Stream_h

#include "Print.h"

class Stream : public Print {
  protected:
    unsigned long _timeout = 1000;
    unsigned long _startMillis = 0;
  public:
    virtual int available() = 0;
    virtual int read() = 0;
    virtual int peek() = 0;
};

#endif
