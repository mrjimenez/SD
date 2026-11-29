// Force-included before every source: skip SdFatUtil.h, whose FreeRam()
// casts pointers to int and does not build on a 64-bit host. Nothing in the
// library sources uses it.
#define SdFatUtil_h
