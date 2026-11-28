#pragma once
namespace Font {
inline int size = 12, gap = 1, writes = 0;
inline bool bionic = true, halfGaps = true;
void invalidateLayoutCache();
inline int currentBodySize() { return size; }
inline int currentLineGap() { return gap; }
inline bool bionicEnabled() { return bionic; }
inline bool halfParagraphGapsEnabled() { return halfGaps; }
inline void setBodySize(int v) {
  size = v;
  ++writes;
}
inline void setLineGap(int v) {
  gap = v;
  ++writes;
}
inline void setBionic(bool v) {
  bionic = v;
  ++writes;
}
inline void setHalfParagraphGaps(bool v) {
  halfGaps = v;
  ++writes;
}
} // namespace Font
