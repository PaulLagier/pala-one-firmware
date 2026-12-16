#include "test_framework.h"
#include "pure/word_cursor.h"

#include <cstring>

TEST_CASE("readWordAt skips whitespace and stops at the limit") {
  StringReadStream s("  one\r\ntwo\tthree");
  char buf[16];
  uint32_t end = 0;
  CHECK_EQ(readWordAt(s, 0, 16, buf, sizeof(buf), &end), 2u);
  CHECK(strcmp(buf, "one") == 0);
  CHECK_EQ(end, 5u);
  CHECK_EQ(readWordAt(s, end, 16, buf, sizeof(buf), &end), 7u);
  CHECK(strcmp(buf, "two") == 0);
  // A word crossing the limit is cut there; an empty range yields `limit`.
  CHECK_EQ(readWordAt(s, 10, 13, buf, sizeof(buf), &end), 11u);
  CHECK(strcmp(buf, "th") == 0);
  CHECK_EQ(readWordAt(s, 5, 7, buf, sizeof(buf), &end), 7u);
  CHECK(buf[0] == '\0');
  CHECK_EQ(end, 7u);
}

TEST_CASE("readWordAt never splits a UTF-8 sequence") {
  StringReadStream s("caf\xC3\xA9s");
  char buf[5]; // room for "caf" + 1 byte: the 2-byte é must be dropped
  CHECK_EQ(readWordAt(s, 0, 6, buf, sizeof(buf), nullptr), 0u);
  CHECK(strcmp(buf, "caf") == 0);
  char full[6];
  readWordAt(s, 0, 6, full, sizeof(full), nullptr);
  CHECK(strcmp(full, "caf\xC3\xA9") == 0);
}

TEST_CASE("prevWordStart finds the word before the cursor") {
  StringReadStream s(" alpha beta\ngamma");
  CHECK_EQ(prevWordStart(s, 0, 12), 7u); // before "gamma" -> "beta"
  CHECK_EQ(prevWordStart(s, 0, 7), 1u);  // before "beta"  -> "alpha"
  CHECK_EQ(prevWordStart(s, 0, 1), 1u);  // first word: none
  CHECK_EQ(prevWordStart(s, 6, 12), 7u); // scan starts mid-range
}
