#include "md_stream.h"

#include <new>

MdReadStream::MdReadStream(IReadStream& inner)
    : in_(inner), w_(new (std::nothrow) Work), size_(inner.size()) {}

MdReadStream::~MdReadStream() { delete w_; }

bool MdReadStream::seek(uint32_t pos) {
  if (pos > size_) return false;
  pos_ = pos;
  return true;
}

int MdReadStream::read() {
  if (pos_ >= size_) return -1;
  if (!load(pos_)) {
    if (!in_.seek(pos_)) return -1;
    int b = in_.read();
    if (b >= 0) pos_++;
    return b;
  }
  return (uint8_t)w_->unit[pos_++ - unitStart_];
}

MdStyleState MdReadStream::styleAt(uint32_t pos) {
  MdStyleState st;
  if (pos == 0 || pos > size_) return st;
  // `pos` itself may be EOF; the unit holding pos-1 decides the style.
  if (!load(pos < size_ ? pos : pos - 1)) return st;
  uint32_t n = pos - unitStart_;
  if (n > unitLen_) n = unitLen_;
  mdAdvanceStyle(w_->unit, n, &st);
  return st;
}

// Byte after the last `\n` before `pos` (0 if none). Reads backwards in
// small chunks so a buffered inner stream refills rarely.
uint32_t MdReadStream::paragraphStartBefore(uint32_t pos) {
  constexpr uint32_t kChunk = 256;
  uint32_t end = pos;
  while (end > 0) {
    const uint32_t from = end > kChunk ? end - kChunk : 0;
    if (!in_.seek(from)) return 0;
    uint32_t lastNl = UINT32_MAX;
    for (uint32_t p = from; p < end; p++) {
      if (in_.read() == '\n') lastNl = p;
    }
    if (lastNl != UINT32_MAX) return lastNl + 1;
    end = from;
  }
  return 0;
}

bool MdReadStream::load(uint32_t pos) {
  if (!w_) return false;
  if (unitValid_ && pos >= unitStart_ && pos < unitStart_ + unitLen_) return true;

  uint32_t para;
  const uint32_t unitEnd = unitStart_ + unitLen_;
  if (unitValid_ && pos == unitEnd) {
    // Sequential read into the next unit: no backward scan needed.
    para = (w_->unit[unitLen_ - 1] == '\n') ? pos : unitPara_;
  } else {
    para = paragraphStartBefore(pos);
  }
  const uint32_t start = para + ((pos - para) / kMdUnitMax) * kMdUnitMax;

  unitValid_ = false;
  if (!in_.seek(start)) return false;
  uint32_t n = 0;
  while (n < kMdUnitMax && start + n < size_) {
    int b = in_.read();
    if (b < 0) break;
    w_->unit[n++] = (char)b;
    if (b == '\n') break;
  }
  if (n == 0) return false;

  const size_t textLen = (w_->unit[n - 1] == '\n') ? n - 1 : n;
  mdResolveUnit(w_->unit, textLen, start == para, w_->delims, kMdMaxDelims);
  unitStart_ = start;
  unitLen_ = n;
  unitPara_ = para;
  unitValid_ = true;
  return pos < start + n;
}
