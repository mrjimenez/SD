// Sd2Card replacement backed by a FAT image file (path in $SD_IMAGE).
#include <Arduino.h>
#include "utility/Sd2Card.h"
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>

HostSerial Serial;

static int img_fd = -1;

uint8_t Sd2Card::init(uint8_t, uint8_t) {
  const char *path = getenv("SD_IMAGE");
  if (!path) {
    fprintf(stderr, "SD_IMAGE not set\n");
    return false;
  }
  if (img_fd < 0) {
    img_fd = open(path, O_RDWR);
  }
  type(SD_CARD_TYPE_SD2);
  return img_fd >= 0;
}

uint8_t Sd2Card::setSpiClock(uint32_t) {
  return true;
}

uint8_t Sd2Card::readBlock(uint32_t block, uint8_t *dst) {
  return pread(img_fd, dst, 512, (off_t)block * 512) == 512;
}

uint8_t Sd2Card::writeBlock(uint32_t block, const uint8_t *src, uint8_t) {
  return pwrite(img_fd, src, 512, (off_t)block * 512) == 512;
}

uint8_t Sd2Card::isBusy(void) {
  return false;
}

uint8_t Sd2Card::readData(uint32_t block, uint16_t offset, uint16_t count, uint8_t *dst) {
  return pread(img_fd, dst, count, (off_t)block * 512 + offset) == count;
}
