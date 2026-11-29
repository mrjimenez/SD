// Host tests for the lifetime and copy semantics of File.
//
//   test             lists the cases
//   test <case>      runs a case against the card image in $SD_IMAGE
//   test expect <case>
//                    prints what the card must hold after the case, one
//                    "PATH/" per directory and "PATH<TAB>CONTENTS" per file,
//                    for run.sh to check with mtools, independently of the
//                    library
#include <SD.h>
#include <stdio.h>

extern "C" size_t __sanitizer_get_current_allocated_bytes();

static int failures = 0;
#define CHECK(cond) do { \
    if (!(cond)) { \
      printf("  CHECK failed: %s (line %d)\n", #cond, __LINE__); \
      failures++; \
    } \
  } while (0)

static size_t heap() {
  return __sanitizer_get_current_allocated_bytes();
}

static void writeFile(const char *name, const char *text) {
  File f = SD.open(name, FILE_WRITE);
  f.print(text);
  f.close();
}

// Temporaries and Files dropped without close() must not leak.
static void t_leak() {
  writeFile("A.TXT", "abc");
  size_t before = heap();
  for (int i = 0; i < 100; i++) {
    if (SD.open("A.TXT")) {
    }
    SD.open("A.TXT");
    {
      File f = SD.open("A.TXT");
      f.read();
    }
  }
  long growth = (long)(heap() - before);
  printf("  heap growth: %ld bytes\n", growth);
  CHECK(growth == 0);
}

// A File passed by value shares position and size with the caller's File.
static void writeHeader(File f) {
  f.print("hdr,");
}
static void t_byvalue() {
  File f = SD.open("B.TXT", FILE_WRITE);
  writeHeader(f);
  f.print("data");
  CHECK(f.position() == 8);
  CHECK(f.size() == 8);
  f.close();
}

// Closing one copy closes the file for every copy, without dangling pointers.
static void t_closecopy() {
  writeFile("C.TXT", "xyz");
  File a = SD.open("C.TXT");
  File b = a;
  CHECK(b.read() == 'x');
  a.close();
  CHECK(!a);
  CHECK(!b);
  CHECK(b.read() == -1);
  CHECK(b.available() == 0);
  b.close();
}

// Assigning over an open File closes the old file, so its data is saved.
static void t_assign() {
  writeFile("E.TXT", "e");
  size_t before = heap();
  {
    File f = SD.open("D.TXT", FILE_WRITE);
    f.print("written");
    f = SD.open("E.TXT");
    CHECK(f.read() == 'e');
    f = f;  // self-assignment keeps the file open
    CHECK(f);
    CHECK(f.read() == -1);
    f.close();
  }
  long growth = (long)(heap() - before);
  printf("  heap growth: %ld bytes\n", growth);
  CHECK(growth == 0);
}

// A File going out of scope without close() still saves its data.
static void t_scope() {
  File f = SD.open("F.TXT", FILE_WRITE);
  f.print("scoped");
}

// The listfiles example pattern: recursion with File passed by value.
static int count;
static void walk(File dir) {
  while (true) {
    File entry = dir.openNextFile();
    if (!entry) {
      break;
    }
    count++;
    if (entry.isDirectory()) {
      walk(entry);
    }
    entry.close();
  }
}
static void t_listfiles() {
  SD.mkdir("DIR1/SUB");
  writeFile("DIR1/G.TXT", "g");
  writeFile("DIR1/SUB/H.TXT", "h");
  writeFile("I.TXT", "i");
  size_t before = heap();
  count = 0;
  File root = SD.open("/");
  walk(root);
  root.close();
  long growth = (long)(heap() - before);
  printf("  entries: %d, heap growth: %ld bytes\n", count, growth);
  CHECK(count == 5);  // DIR1, SUB, G.TXT, H.TXT, I.TXT
  CHECK(growth == 0);
}

struct Case {
  const char *name;
  void (*fn)();
  const char *expect;  // card contents afterwards, see the top of this file
};
static const Case cases[] = {
  {"leak", t_leak, "A.TXT\tabc\n"},
  {"byvalue", t_byvalue, "B.TXT\thdr,data\n"},
  {"closecopy", t_closecopy, "C.TXT\txyz\n"},
  {"assign", t_assign, "D.TXT\twritten\nE.TXT\te\n"},
  {"scope", t_scope, "F.TXT\tscoped\n"},
  {"listfiles", t_listfiles,
   "DIR1/\nDIR1/SUB/\nDIR1/G.TXT\tg\nDIR1/SUB/H.TXT\th\nI.TXT\ti\n"},
};

static const Case *find(const char *name) {
  for (const Case &c : cases) {
    if (strcmp(c.name, name) == 0) {
      return &c;
    }
  }
  printf("unknown case %s\n", name);
  return 0;
}

int main(int argc, char **argv) {
  if (argc == 1) {
    for (const Case &c : cases) {
      printf("%s\n", c.name);
    }
    return 0;
  }
  if (argc == 3 && strcmp(argv[1], "expect") == 0) {
    const Case *c = find(argv[2]);
    if (!c) {
      return 2;
    }
    fputs(c->expect, stdout);
    return 0;
  }
  if (argc != 2) {
    printf("usage: %s [case | expect case]\n", argv[0]);
    return 2;
  }
  const Case *c = find(argv[1]);
  if (!c) {
    return 2;
  }
  if (!SD.begin()) {
    printf("SD.begin failed\n");
    return 2;
  }
  c->fn();
  return failures ? 1 : 0;
}
