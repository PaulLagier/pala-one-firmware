// Headless front end: virtual clock, input from a script.
//
// Script lines (times in ms unless suffixed with s):
//   short | double | triple | quad | long | verylong | clickhold
//                    a gesture, then 900 ms for the classifier to settle
//   down | up        raw button edges
//   hold 1200        press for 1200 ms
//   wait 500 | wait 2s
//   shot out.png     save what the panel shows at this moment
//   boot             power cycle (like pulling the battery)
//   realtime 30s     let 30 s pass on the wall clock, so something outside
//                    can talk to the device (curl against the web pages)
//   # comment
#ifndef PALA_SIM_SCRIPT_FRONTEND_H
#define PALA_SIM_SCRIPT_FRONTEND_H

#include <chrono>
#include <string>
#include <vector>

#include "device.h"

namespace sim {

class ScriptFrontend : public Frontend {
public:
  // Returns false and fills `err` on a parse error.
  bool load(std::istream& in, std::string& err);
  void setFramesDir(const std::string& d) { framesDir_ = d; }
  void setScale(int s) { scale_ = s; }

  uint64_t now() override { return now_; }
  void setClock(uint64_t us) override;
  bool wait(uint64_t until, Edge& e) override;
  bool poll(Edge& e) override;
  void present(const uint8_t* ink, bool full) override;

private:
  enum Kind { EdgeDown, EdgeUp, Shot, Boot, Realtime, End };
  struct Ev { uint64_t t; Kind kind; std::string arg; };
  std::vector<Ev> evs_;
  size_t next_ = 0;
  uint64_t now_ = 0;
  uint64_t start_ = 0;   // log times are relative to this
  std::string framesDir_;
  int scale_ = 3;
  int frameNo_ = 0;
  // Inside a `realtime` window, virtual time follows the wall clock.
  void advanceTo(uint64_t t);
  uint64_t rtEnd_ = 0, rtBase_ = 0;
  std::chrono::steady_clock::time_point rtWall_;
};

}  // namespace sim

#endif
