# Host tests

Builds the library on a Linux host, with AddressSanitizer and
UndefinedBehaviorSanitizer, and runs it on a small FAT16 image instead of an
SD card. `stubs/` holds a minimal `Arduino.h`/`Print`/`Stream`, and
`fake_card.cpp` replaces `Sd2Card` with reads and writes to the image file.

Each case in `test.cpp` runs in its own process on a fresh image. Afterwards,
`run.sh` checks the image with Linux tools only, without going through the
library: `fsck.fat` for consistency, `mdir` and `mtype` for the files and their
contents.

```sh
extras/test/run.sh             # tests ../../src
extras/test/run.sh path/to/src # tests another copy of the library
mdir -i extras/test/out/leak.img -/ ::   # inspect an image afterwards
```

Requirements: `g++`, `dosfstools` and `mtools`.
