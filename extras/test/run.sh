#!/bin/bash
# Builds the library for the host with ASan/UBSan and runs each test case in
# its own process on a fresh FAT16 image. The image is then checked with Linux
# tools only: fsck.fat for consistency, mdir and mtype for the files and their
# contents. The images and sanitizer logs stay in out/ for inspection, e.g.
# mdir -i out/leak.img ::
#
# Usage: run.sh [library src directory]   (default: ../../src)
# Needs: g++, dosfstools, mtools
set -u
here=$(cd "$(dirname "$0")" && pwd)
src=$(cd "${1:-$here/../../src}" && pwd) || exit 2
out=$here/out
mkdir -p "$out"
export MTOOLS_SKIP_CHECK=1 MTOOLSRC=/dev/null

# The UBSan vptr check is left out: its runtime cache shows up as heap growth.
# -Wno-overloaded-virtual: SdFile::write(uint8_t) in utility/SdFat.h hides
# Print::write(const uint8_t*, size_t), as it does with the real Arduino Print.
rm -f "$out/test"
g++ -std=gnu++17 -g -O1 -Wall -Wextra -Wno-overloaded-virtual \
  -fsanitize=address,undefined -fno-sanitize=vptr -fno-omit-frame-pointer \
  -D__arm__ -include "$here/stubs/force.h" -I"$here/stubs" -I"$src" \
  "$here/test.cpp" "$here/fake_card.cpp" \
  "$src/File.cpp" "$src/SD.cpp" "$src/utility/SdFile.cpp" "$src/utility/SdVolume.cpp" \
  -o "$out/test" 2>"$out/build.log"
grep -E "error|/(File\.cpp|SD\.cpp|SD\.h|test\.cpp|fake_card\.cpp|stubs/[^:]*):[0-9]+:[0-9]+: warning" "$out/build.log"
[ -x "$out/test" ] || exit 2

# 8 MiB FAT16 with 1-sector clusters (the library does not support FAT12)
rm -f "$out/pristine.img"
mkfs.fat -C -F 16 -s 1 "$out/pristine.img" 8192 >/dev/null || exit 2

# Prints what differs between the image and the case's expectations.
check_image() { # $1=case $2=image
  local expect path text
  expect=$("$out/test" expect "$1")
  diff <(echo "$expect" | cut -f1 | sort) \
       <(mdir -i "$2" -/ -b :: | sed 's|^::/||' | tr a-z A-Z | sort) |
    sed -n 's/^</  missing: /p; s/^>/  unexpected: /p'
  echo "$expect" | grep $'\t' | while IFS=$'\t' read -r path text; do
    if ! cmp -s <(printf '%s' "$text") <(mtype -i "$2" "::$path" 2>&1); then
      echo "  $path: expected \"$text\", got \"$(mtype -i "$2" "::$path" 2>&1)\""
    fi
  done
  fsck.fat -n "$2" | grep -vE "^fsck.fat |^$2: [0-9]+ files" | sed 's/^/  fsck: /'
}

fail=0
for c in $("$out/test"); do
  img=$out/$c.img
  cp "$out/pristine.img" "$img"
  log=$(ASAN_OPTIONS=detect_leaks=0 SD_IMAGE="$img" "$out/test" "$c" 2>"$out/$c.log")
  rc=$?
  problems=$(check_image "$c" "$img")
  if [ $rc -eq 0 ] && [ -z "$problems" ]; then
    echo "PASS $c"
  else
    echo "FAIL $c"
    fail=1
  fi
  [ -n "$log" ] && echo "$log"
  grep "^SUMMARY: " "$out/$c.log" | sed "s|^|  |; s|\$| (see out/$c.log)|"
  [ -n "$problems" ] && echo "$problems"
done
exit $fail
