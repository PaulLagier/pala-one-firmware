#ifndef PALA_PURE_WORD_CURSOR_H
#define PALA_PURE_WORD_CURSOR_H

#include "stream.h"

// Word-at-a-time navigation over a book stream (single-word reading mode).
// Words are runs of non-whitespace bytes; scans only move forward.

// Copy the first word in [pos, limit) into `buf` (at most cap-1 bytes, never
// splitting a UTF-8 sequence; always NUL-terminated). Returns its start, or
// `limit` when the range holds no word. `*end` receives the offset after it.
uint32_t readWordAt(IReadStream &stream, uint32_t pos, uint32_t limit, char *buf, size_t cap,
                    uint32_t *end);

// Start of the last word that begins in [from, cur), or `cur` if none.
uint32_t prevWordStart(IReadStream &stream, uint32_t from, uint32_t cur);

#endif // PALA_PURE_WORD_CURSOR_H
