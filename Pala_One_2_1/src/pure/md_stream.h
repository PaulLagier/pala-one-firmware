#ifndef PALA_PURE_MD_STREAM_H
#define PALA_PURE_MD_STREAM_H

#include "md_style.h"
#include "stream.h"

// IReadStream over a markdown book that serves resolved bytes (see
// md_style.h): same size, same offsets, markers swapped for control bytes.
// Page offsets, the on-disk page cache and bookmarks all stay valid.
//
// Resolution unit = one source line (paragraph), `\n` included. A paragraph
// longer than kMdUnitMax is cut into kMdUnitMax slices counted from its
// first byte, so any entry point sees the same slices. Each unit is
// resolved on first touch and kept until a read leaves it.
//
// Falls back to passing raw bytes through if the ~6.6 KB work buffer can't
// be allocated.
class MdReadStream : public IReadStream {
public:
  explicit MdReadStream(IReadStream& inner);
  ~MdReadStream() override;
  MdReadStream(const MdReadStream&) = delete;
  MdReadStream& operator=(const MdReadStream&) = delete;

  int read() override;
  bool seek(uint32_t pos) override;
  uint32_t position() override { return pos_; }
  size_t size() override { return size_; }
  bool available() override { return pos_ < size_; }

  // Style in effect just before byte `pos`: the markers from the start of
  // its unit up to `pos`, replayed from a clean state.
  MdStyleState styleAt(uint32_t pos);

private:
  struct Work {
    char unit[kMdUnitMax];
    MdDelim delims[kMdMaxDelims];
  };

  bool load(uint32_t pos);
  uint32_t paragraphStartBefore(uint32_t pos);

  IReadStream& in_;
  Work* w_ = nullptr;
  size_t size_ = 0;
  uint32_t pos_ = 0;
  bool unitValid_ = false;
  uint32_t unitStart_ = 0;  // first byte of the loaded unit
  uint32_t unitLen_ = 0;    // bytes in w_->unit, trailing `\n` included
  uint32_t unitPara_ = 0;   // start of the paragraph the unit belongs to
};

#endif  // PALA_PURE_MD_STREAM_H
