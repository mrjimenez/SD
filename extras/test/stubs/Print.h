// Minimal host-side Print, same virtual interface as the Arduino cores.
#ifndef Print_h
#define Print_h

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

class Print {
    int write_error = 0;
  protected:
    void setWriteError(int err = 1) { write_error = err; }
  public:
    virtual ~Print() {}
    int getWriteError() { return write_error; }
    void clearWriteError() { setWriteError(0); }

    virtual size_t write(uint8_t) = 0;
    virtual size_t write(const uint8_t *buffer, size_t size) {
      size_t n = 0;
      while (size--) {
        if (write(*buffer++)) n++;
        else break;
      }
      return n;
    }
    size_t write(const char *str) {
      return str ? write((const uint8_t *)str, strlen(str)) : 0;
    }
    virtual int availableForWrite() { return 0; }
    virtual void flush() {}

    size_t print(const char *s) { return write(s); }
    size_t print(char c) { return write((uint8_t)c); }
    size_t print(unsigned long n, int base = DEC_BASE) { return printNum(n, base); }
    size_t print(long n, int base = DEC_BASE) { return printNum(n, base); }
    size_t print(unsigned int n, int base = DEC_BASE) { return printNum(n, base); }
    size_t print(int n, int base = DEC_BASE) { return printNum(n, base); }
    size_t println() { return write("\r\n"); }
    template <typename T> size_t println(T v) { size_t n = print(v); return n + println(); }
    template <typename T> size_t println(T v, int base) { size_t n = print(v, base); return n + println(); }

  private:
    static const int DEC_BASE = 10;
    size_t printNum(long n, int base) {
      char buf[32];
      snprintf(buf, sizeof(buf), base == 16 ? "%lx" : "%ld", n);
      return write(buf);
    }
};

#endif
