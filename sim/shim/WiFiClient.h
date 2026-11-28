// The connection a WebServer handler streams its response to. Wraps the
// server's socket; the server owns and closes it.
#ifndef SIM_WIFICLIENT_H
#define SIM_WIFICLIENT_H
#include "Arduino.h"
class WiFiClient : public Stream {
public:
  WiFiClient() = default;
  explicit WiFiClient(int fd) : fd_(fd) {}
  size_t write(uint8_t b) override { return write(&b, 1); }
  size_t write(const uint8_t* p, size_t n) override;
  using Print::write;
  int available() override { return 0; }
  int read() override { return -1; }
  bool connected() { return fd_ >= 0; }
  void stop() {}
  explicit operator bool() { return fd_ >= 0; }
private:
  int fd_ = -1;
};
#endif
