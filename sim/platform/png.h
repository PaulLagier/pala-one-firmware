#ifndef PALA_SIM_PNG_H
#define PALA_SIM_PNG_H
#include <cstdint>
#include <string>
namespace sim {
// Write a panel frame (1 = ink) as a grayscale PNG, the way the user sees it
// (rotated 180° unless `rotate` is false), scaled by `scale`.
bool writeFramePng(const std::string& path, const uint8_t* ink, int scale, bool rotate);
}
#endif
