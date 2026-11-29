#include "qr_code.h"

#include <string.h>

namespace {

struct QrVersionSpec {
  uint8_t size;
  uint8_t dataCodewords;
  uint8_t blocks;
  uint8_t ecPerBlock;
  uint8_t maxBytes;
};

// ISO/IEC 18004 Versions 1..6 at ECC Level L, 8-bit byte mode.
// Max byte payload = floor((dataCodewords * 8 - 4 mode bits - 8 count bits) / 8).
constexpr QrVersionSpec kVersionSpecs[] = {
    {21, 19, 1, 7, 17},    // V1: 26 total = 19 data + 7 ECC
    {25, 34, 1, 10, 32},   // V2: 44 total = 34 data + 10 ECC
    {29, 55, 1, 15, 53},   // V3: 70 total = 55 data + 15 ECC
    {33, 80, 1, 20, 78},   // V4: 100 total = 80 data + 20 ECC
    {37, 108, 1, 26, 106}, // V5: 134 total = 108 data + 26 ECC
    {41, 136, 2, 18, 134}, // V6: 172 total = 2*(68 data + 18 ECC)
};

constexpr size_t kMaxAllCodewords = 172;
constexpr int kMaxEcPerBlock = 26;
constexpr int kMaxDataCodewords = 136;

uint8_t gfMul(uint8_t x, uint8_t y) {
  uint8_t r = 0;
  for (int i = 0; i < 8; ++i) {
    if (y & 1u) {
      r ^= x;
    }
    const bool hi = (x & 0x80u) != 0;
    x = static_cast<uint8_t>(x << 1);
    if (hi) {
      x ^= 0x1du; // x^8 + x^4 + x^3 + x^2 + 1 (0x11d)
    }
    y >>= 1;
  }
  return r;
}

void rsComputeDivisor(int ecCount, uint8_t *coef) {
  memset(coef, 0, static_cast<size_t>(ecCount));
  coef[ecCount - 1] = 1;
  uint8_t root = 1;
  for (int i = 0; i < ecCount; ++i) {
    for (int j = 0; j < ecCount; ++j) {
      coef[j] = gfMul(coef[j], root);
      if (j + 1 < ecCount) {
        coef[j] ^= coef[j + 1];
      }
    }
    root = gfMul(root, 0x02);
  }
}

void rsComputeRemainder(const uint8_t *data, size_t dataLen, const uint8_t *divisor, int ecCount,
                        uint8_t *rem) {
  memset(rem, 0, static_cast<size_t>(ecCount));
  for (size_t i = 0; i < dataLen; ++i) {
    const uint8_t factor = data[i] ^ rem[0];
    if (ecCount > 1) {
      memmove(&rem[0], &rem[1], static_cast<size_t>(ecCount - 1));
    }
    rem[ecCount - 1] = 0;
    for (int j = 0; j < ecCount; ++j) {
      rem[j] ^= gfMul(divisor[j], factor);
    }
  }
}

void appendBits(uint32_t val, int numBits, uint8_t *out, int &bitLen) {
  for (int i = numBits - 1; i >= 0; --i) {
    const int byteIdx = bitLen >> 3;
    const int shift = 7 - (bitLen & 7);
    if ((val >> i) & 1u) {
      out[byteIdx] |= static_cast<uint8_t>(1u << shift);
    }
    ++bitLen;
  }
}

void setFunctionModule(QrMatrix &m, uint8_t *isFunc, int x, int y, bool dark) {
  const int idx = y * m.size + x;
  m.modules[idx] = dark ? 1 : 0;
  isFunc[idx] = 1;
}

void drawFinderWithSeparator(QrMatrix &m, uint8_t *isFunc, int cx, int cy) {
  for (int dy = -4; dy <= 4; ++dy) {
    for (int dx = -4; dx <= 4; ++dx) {
      const int x = cx + dx;
      const int y = cy + dy;
      if (x < 0 || y < 0 || x >= m.size || y >= m.size) {
        continue;
      }
      const int adx = dx < 0 ? -dx : dx;
      const int ady = dy < 0 ? -dy : dy;
      const int dist = adx > ady ? adx : ady;
      const bool dark = (dist != 2 && dist != 4);
      setFunctionModule(m, isFunc, x, y, dark);
    }
  }
}

void drawAlignmentPattern(QrMatrix &m, uint8_t *isFunc, int cx, int cy) {
  for (int dy = -2; dy <= 2; ++dy) {
    for (int dx = -2; dx <= 2; ++dx) {
      const int adx = dx < 0 ? -dx : dx;
      const int ady = dy < 0 ? -dy : dy;
      const int dist = adx > ady ? adx : ady;
      setFunctionModule(m, isFunc, cx + dx, cy + dy, dist != 1);
    }
  }
}

void drawFormatBits(QrMatrix &m, uint8_t *isFunc, int mask) {
  // Format data = (ECL_L(01) << 3) | mask. BCH(15, 5) with generator 0x537 and XOR 0x5412.
  const int data = (1 << 3) | (mask & 7);
  int rem = data;
  for (int i = 0; i < 10; ++i) {
    rem = (rem << 1) ^ (((rem >> 9) & 1) * 0x537);
  }
  const int bits = ((data << 10) | rem) ^ 0x5412;

  for (int i = 0; i <= 5; ++i) {
    setFunctionModule(m, isFunc, 8, i, ((bits >> i) & 1) != 0);
  }
  setFunctionModule(m, isFunc, 8, 7, ((bits >> 6) & 1) != 0);
  setFunctionModule(m, isFunc, 8, 8, ((bits >> 7) & 1) != 0);
  setFunctionModule(m, isFunc, 7, 8, ((bits >> 8) & 1) != 0);
  for (int i = 9; i < 15; ++i) {
    setFunctionModule(m, isFunc, 14 - i, 8, ((bits >> i) & 1) != 0);
  }

  for (int i = 0; i < 8; ++i) {
    setFunctionModule(m, isFunc, m.size - 1 - i, 8, ((bits >> i) & 1) != 0);
  }
  for (int i = 8; i < 15; ++i) {
    setFunctionModule(m, isFunc, 8, m.size - 15 + i, ((bits >> i) & 1) != 0);
  }
  // Fixed dark module at (8, size - 8).
  setFunctionModule(m, isFunc, 8, m.size - 8, true);
}

void drawFunctionPatterns(QrMatrix &m, uint8_t *isFunc, int versionIndex) {
  // Timing patterns first (finders and alignment overwrite intersections as defined).
  for (int i = 0; i < m.size; ++i) {
    setFunctionModule(m, isFunc, 6, i, (i % 2) == 0);
    setFunctionModule(m, isFunc, i, 6, (i % 2) == 0);
  }

  // Three finder patterns + white separators.
  drawFinderWithSeparator(m, isFunc, 3, 3);
  drawFinderWithSeparator(m, isFunc, m.size - 4, 3);
  drawFinderWithSeparator(m, isFunc, 3, m.size - 4);

  // Versions 2..6 have a single non-overlapping alignment pattern at (N-7, N-7).
  if (versionIndex >= 1) {
    drawAlignmentPattern(m, isFunc, m.size - 7, m.size - 7);
  }

  // Dummy format info to reserve function coordinates before data placement.
  drawFormatBits(m, isFunc, 0);
}

void placeCodewords(QrMatrix &m, const uint8_t *isFunc, const uint8_t *allCw, size_t allCwLen) {
  size_t bitIdx = 0;
  const size_t totalBits = allCwLen * 8u;
  bool upward = true;

  for (int right = m.size - 1; right >= 1; right -= 2) {
    if (right == 6) {
      --right;
    }
    for (int vert = 0; vert < m.size; ++vert) {
      const int y = upward ? (m.size - 1 - vert) : vert;
      for (int shift = 0; shift < 2; ++shift) {
        const int x = right - shift;
        if (isFunc[y * m.size + x]) {
          continue;
        }
        bool dark = false;
        if (bitIdx < totalBits) {
          dark = ((allCw[bitIdx >> 3] >> (7u - (bitIdx & 7u))) & 1u) != 0;
          ++bitIdx;
        }
        m.modules[y * m.size + x] = dark ? 1 : 0;
      }
    }
    upward = !upward;
  }
}

bool maskMatches(int mask, int x, int y) {
  switch (mask) {
  case 0:
    return ((x + y) % 2) == 0;
  case 1:
    return (y % 2) == 0;
  case 2:
    return (x % 3) == 0;
  case 3:
    return ((x + y) % 3) == 0;
  case 4:
    return (((y / 2) + (x / 3)) % 2) == 0;
  case 5:
    return (((x * y) % 2) + ((x * y) % 3)) == 0;
  case 6:
    return ((((x * y) % 2) + ((x * y) % 3)) % 2) == 0;
  case 7:
  default:
    return ((((x + y) % 2) + ((x * y) % 3)) % 2) == 0;
  }
}

void applyDataMask(QrMatrix &m, const uint8_t *isFunc, int mask) {
  for (int y = 0; y < m.size; ++y) {
    for (int x = 0; x < m.size; ++x) {
      const int idx = y * m.size + x;
      if (!isFunc[idx] && maskMatches(mask, x, y)) {
        m.modules[idx] ^= 1u;
      }
    }
  }
}

int finderPenaltyInLine(const uint8_t *line, int n) {
  int penalty = 0;
  for (int i = 0; i <= n - 11; ++i) {
    const bool forward = line[i] == 1 && line[i + 1] == 0 && line[i + 2] == 1 &&
                         line[i + 3] == 1 && line[i + 4] == 1 && line[i + 5] == 0 &&
                         line[i + 6] == 1 && line[i + 7] == 0 && line[i + 8] == 0 &&
                         line[i + 9] == 0 && line[i + 10] == 0;
    const bool backward = line[i] == 0 && line[i + 1] == 0 && line[i + 2] == 0 &&
                          line[i + 3] == 0 && line[i + 4] == 1 && line[i + 5] == 0 &&
                          line[i + 6] == 1 && line[i + 7] == 1 && line[i + 8] == 1 &&
                          line[i + 9] == 0 && line[i + 10] == 1;
    if (forward) {
      penalty += 40;
    }
    if (backward) {
      penalty += 40;
    }
  }
  return penalty;
}

int computePenaltyScore(const QrMatrix &m) {
  int penalty = 0;
  uint8_t colBuf[QrMatrix::kMaxSize];

  // Rule 1 & Rule 3 across rows and columns.
  for (int i = 0; i < m.size; ++i) {
    const uint8_t *row = &m.modules[i * m.size];
    int runColor = -1;
    int runLen = 0;
    for (int x = 0; x < m.size; ++x) {
      if (row[x] == runColor) {
        ++runLen;
        if (runLen == 5) {
          penalty += 3;
        } else if (runLen > 5) {
          penalty += 1;
        }
      } else {
        runColor = row[x];
        runLen = 1;
      }
    }
    penalty += finderPenaltyInLine(row, m.size);

    runColor = -1;
    runLen = 0;
    for (int y = 0; y < m.size; ++y) {
      const uint8_t c = m.modules[y * m.size + i];
      colBuf[y] = c;
      if (c == runColor) {
        ++runLen;
        if (runLen == 5) {
          penalty += 3;
        } else if (runLen > 5) {
          penalty += 1;
        }
      } else {
        runColor = c;
        runLen = 1;
      }
    }
    penalty += finderPenaltyInLine(colBuf, m.size);
  }

  // Rule 2: 2x2 solid blocks.
  for (int y = 0; y < m.size - 1; ++y) {
    for (int x = 0; x < m.size - 1; ++x) {
      const uint8_t c = m.modules[y * m.size + x];
      if (c == m.modules[y * m.size + (x + 1)] && c == m.modules[(y + 1) * m.size + x] &&
          c == m.modules[(y + 1) * m.size + (x + 1)]) {
        penalty += 3;
      }
    }
  }

  // Rule 4: proportion of dark modules.
  int dark = 0;
  const int total = m.size * m.size;
  for (int i = 0; i < total; ++i) {
    if (m.modules[i] != 0) {
      ++dark;
    }
  }
  const int k = ((dark * 20 - total * 10) < 0 ? -(dark * 20 - total * 10) : (dark * 20 - total * 10)) / total;
  penalty += k * 10;

  return penalty;
}

bool appendEscaped(const char *src, char *out, size_t outCap, size_t &pos) {
  for (const char *p = src; *p != '\0'; ++p) {
    const char ch = *p;
    const bool needsEscape = (ch == '\\' || ch == ';' || ch == ',' || ch == ':');
    if (needsEscape) {
      if (pos + 2u >= outCap) {
        return false;
      }
      out[pos++] = '\\';
      out[pos++] = ch;
    } else {
      if (pos + 1u >= outCap) {
        return false;
      }
      out[pos++] = ch;
    }
  }
  return true;
}

bool appendLiteral(const char *lit, char *out, size_t outCap, size_t &pos) {
  const size_t n = strlen(lit);
  if (pos + n >= outCap) {
    return false;
  }
  memcpy(&out[pos], lit, n);
  pos += n;
  return true;
}

} // namespace

QrMatrix encodeQrByte(const uint8_t *data, size_t len) {
  QrMatrix result;
  if (data == nullptr && len > 0) {
    return result;
  }

  int versionIdx = -1;
  for (int i = 0; i < static_cast<int>(sizeof(kVersionSpecs) / sizeof(kVersionSpecs[0])); ++i) {
    if (len <= kVersionSpecs[i].maxBytes) {
      versionIdx = i;
      break;
    }
  }
  if (versionIdx < 0) {
    return result;
  }

  const QrVersionSpec &spec = kVersionSpecs[versionIdx];
  uint8_t dataCw[kMaxDataCodewords] = {0};
  int bitLen = 0;
  appendBits(0b0100u, 4, dataCw, bitLen);
  appendBits(static_cast<uint32_t>(len), 8, dataCw, bitLen);
  for (size_t i = 0; i < len; ++i) {
    appendBits(data[i], 8, dataCw, bitLen);
  }

  const int capBits = static_cast<int>(spec.dataCodewords) * 8;
  const int termBits = (capBits - bitLen < 4) ? (capBits - bitLen) : 4;
  appendBits(0, termBits, dataCw, bitLen);
  if ((bitLen & 7) != 0) {
    appendBits(0, 8 - (bitLen & 7), dataCw, bitLen);
  }
  for (int byteIdx = bitLen >> 3, padIdx = 0; byteIdx < spec.dataCodewords; ++byteIdx, ++padIdx) {
    dataCw[byteIdx] = (padIdx & 1) ? 0x11 : 0xec;
  }

  uint8_t divisor[kMaxEcPerBlock] = {0};
  rsComputeDivisor(spec.ecPerBlock, divisor);

  const int blockDataLen = spec.dataCodewords / spec.blocks;
  uint8_t ecBlocks[2][kMaxEcPerBlock] = {{0}};
  for (int b = 0; b < spec.blocks; ++b) {
    rsComputeRemainder(&dataCw[b * blockDataLen], static_cast<size_t>(blockDataLen), divisor,
                       spec.ecPerBlock, ecBlocks[b]);
  }

  uint8_t allCw[kMaxAllCodewords] = {0};
  size_t outPos = 0;
  for (int i = 0; i < blockDataLen; ++i) {
    for (int b = 0; b < spec.blocks; ++b) {
      allCw[outPos++] = dataCw[b * blockDataLen + i];
    }
  }
  for (int i = 0; i < spec.ecPerBlock; ++i) {
    for (int b = 0; b < spec.blocks; ++b) {
      allCw[outPos++] = ecBlocks[b][i];
    }
  }

  result.size = spec.size;
  uint8_t isFunc[QrMatrix::kMaxSize * QrMatrix::kMaxSize] = {0};
  drawFunctionPatterns(result, isFunc, versionIdx);
  placeCodewords(result, isFunc, allCw, outPos);

  int bestMask = 0;
  int bestPenalty = 0x7fffffff;
  for (int mask = 0; mask < 8; ++mask) {
    applyDataMask(result, isFunc, mask);
    drawFormatBits(result, isFunc, mask);
    const int penalty = computePenaltyScore(result);
    if (penalty < bestPenalty) {
      bestPenalty = penalty;
      bestMask = mask;
    }
    applyDataMask(result, isFunc, mask);
  }

  applyDataMask(result, isFunc, bestMask);
  drawFormatBits(result, isFunc, bestMask);
  result.valid = true;
  return result;
}

QrMatrix encodeQrText(const char *text) {
  if (text == nullptr) {
    return QrMatrix{};
  }
  return encodeQrByte(reinterpret_cast<const uint8_t *>(text), strlen(text));
}

size_t formatWifiQrPayload(const char *ssid, const char *pass, char *out, size_t outCap) {
  if (out == nullptr || outCap == 0) {
    return 0;
  }
  out[0] = '\0';
  if (ssid == nullptr || ssid[0] == '\0') {
    return 0;
  }

  const bool hasPass = (pass != nullptr && pass[0] != '\0');
  size_t pos = 0;
  if (!appendLiteral(hasPass ? "WIFI:T:WPA;S:" : "WIFI:T:nopass;S:", out, outCap, pos) ||
      !appendEscaped(ssid, out, outCap, pos)) {
    out[0] = '\0';
    return 0;
  }
  if (hasPass) {
    if (!appendLiteral(";P:", out, outCap, pos) || !appendEscaped(pass, out, outCap, pos)) {
      out[0] = '\0';
      return 0;
    }
  }
  if (!appendLiteral(";;", out, outCap, pos)) {
    out[0] = '\0';
    return 0;
  }
  out[pos] = '\0';
  return pos;
}
