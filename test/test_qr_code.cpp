#include <cstring>

#include "test_framework.h"
#include "pure/qr_code.h"

namespace {

bool checkFinderBox(const QrMatrix &qr, int x0, int y0) {
  for (int dy = 0; dy < 7; ++dy) {
    for (int dx = 0; dx < 7; ++dx) {
      const int cx = dx - 3;
      const int cy = dy - 3;
      const int adx = cx < 0 ? -cx : cx;
      const int ady = cy < 0 ? -cy : cy;
      const int dist = adx > ady ? adx : ady;
      const bool expected = (dist != 2);
      if (qr.get(x0 + dx, y0 + dy) != expected) {
        return false;
      }
    }
  }
  return true;
}

} // namespace

TEST_CASE("formatWifiQrPayload builds standard WPA and open payloads with escaping") {
  char out[128] = {0};

  size_t n = formatWifiQrPayload("PALA-123456", "palaread", out, sizeof(out));
  CHECK(n > 0);
  CHECK_EQ(std::string(out), std::string("WIFI:T:WPA;S:PALA-123456;P:palaread;;"));

  n = formatWifiQrPayload("My;Net:1,2\\3", "p;w:d\\,x", out, sizeof(out));
  CHECK(n > 0);
  CHECK_EQ(std::string(out),
           std::string("WIFI:T:WPA;S:My\\;Net\\:1\\,2\\\\3;P:p\\;w\\:d\\\\\\,x;;"));

  n = formatWifiQrPayload("OpenNet", "", out, sizeof(out));
  CHECK(n > 0);
  CHECK_EQ(std::string(out), std::string("WIFI:T:nopass;S:OpenNet;;"));

  CHECK_EQ(formatWifiQrPayload("", "pass", out, sizeof(out)), size_t(0));
  CHECK_EQ(formatWifiQrPayload("Net", "pass", out, 8), size_t(0));
}

TEST_CASE("encodeQrByte selects appropriate V1..V6 dimensions and rejects overflow") {
  const char *v1Payload = "http://192.168.1"; // 16 bytes -> V1 (21x21)
  QrMatrix q1 = encodeQrText(v1Payload);
  REQUIRE(q1.valid);
  CHECK_EQ(q1.size, 21);

  const char *v2Payload = "http://192.168.4.1"; // 18 bytes -> V2 (25x25)
  QrMatrix q2 = encodeQrText(v2Payload);
  REQUIRE(q2.valid);
  CHECK_EQ(q2.size, 25);

  const char *v3Payload = "WIFI:T:WPA;S:PALA-A1B2C3;P:palaread;;"; // 37 bytes -> V3 (29x29)
  QrMatrix q3 = encodeQrText(v3Payload);
  REQUIRE(q3.valid);
  CHECK_EQ(q3.size, 29);

  uint8_t buf134[134];
  std::memset(buf134, 'A', sizeof(buf134));
  QrMatrix q6 = encodeQrByte(buf134, sizeof(buf134)); // max V6-L (41x41)
  REQUIRE(q6.valid);
  CHECK_EQ(q6.size, 41);

  uint8_t buf135[135];
  std::memset(buf135, 'A', sizeof(buf135));
  QrMatrix qTooBig = encodeQrByte(buf135, sizeof(buf135));
  CHECK(!qTooBig.valid);

  CHECK(!encodeQrByte(nullptr, 5).valid);
  CHECK(encodeQrText("").valid);
}

TEST_CASE("encodeQrByte renders valid finder, timing, dark module, and alignment invariants") {
  for (const char *msg : {"hello", "http://192.168.4.1", "WIFI:T:WPA;S:PALA-010203;P:palaread;;"}) {
    QrMatrix qr = encodeQrText(msg);
    REQUIRE(qr.valid);

    // Three 7x7 finders
    CHECK(checkFinderBox(qr, 0, 0));
    CHECK(checkFinderBox(qr, qr.size - 7, 0));
    CHECK(checkFinderBox(qr, 0, qr.size - 7));

    // White separators
    for (int i = 0; i < 8; ++i) {
      CHECK(!qr.get(7, i));
      CHECK(!qr.get(i, 7));
      CHECK(!qr.get(qr.size - 8, i));
      CHECK(!qr.get(qr.size - 8 + i, 7));
      CHECK(!qr.get(7, qr.size - 8 + i));
      CHECK(!qr.get(i, qr.size - 8));
    }

    // Timing patterns
    for (int i = 8; i <= qr.size - 9; ++i) {
      CHECK_EQ(qr.get(i, 6), (i % 2) == 0);
      CHECK_EQ(qr.get(6, i), (i % 2) == 0);
    }

    // Fixed dark module
    CHECK(qr.get(8, qr.size - 8));

    // Alignment pattern on V2+
    if (qr.size >= 25) {
      const int ac = qr.size - 7;
      CHECK(qr.get(ac, ac));
      CHECK(!qr.get(ac - 1, ac));
      CHECK(qr.get(ac - 2, ac - 2));
    }

    // Out-of-bounds reads stay white
    CHECK(!qr.get(-1, 0));
    CHECK(!qr.get(qr.size, 0));
  }
}
