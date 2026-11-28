#pragma once
// The ESP32 ROM's miniz inflater, as packed_file_stream.h uses it: one
// complete zlib stream into a fixed output buffer. Backed by host zlib.
#include <cstddef>
#include <cstdint>
#include <zlib.h>

enum { TINFL_FLAG_PARSE_ZLIB_HEADER = 1, TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF = 4 };
typedef enum { TINFL_STATUS_FAILED = -1, TINFL_STATUS_DONE = 0 } tinfl_status;
struct tinfl_decompressor { int unused; };
inline void tinfl_init(tinfl_decompressor*) {}
inline tinfl_status tinfl_decompress(tinfl_decompressor*, const uint8_t* in, size_t* inSize,
                                     uint8_t*, uint8_t* out, size_t* outSize, uint32_t) {
  z_stream z{};
  if (inflateInit(&z) != Z_OK) return TINFL_STATUS_FAILED;
  z.next_in = const_cast<Bytef*>(in);
  z.avail_in = uInt(*inSize);
  z.next_out = out;
  z.avail_out = uInt(*outSize);
  const int rc = inflate(&z, Z_FINISH);
  *inSize = z.total_in;
  *outSize = z.total_out;
  inflateEnd(&z);
  return rc == Z_STREAM_END ? TINFL_STATUS_DONE : TINFL_STATUS_FAILED;
}
