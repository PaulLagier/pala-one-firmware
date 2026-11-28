#include "script_frontend.h"

#include <algorithm>
#include <cctype>
#include <thread>
#include <cstdio>
#include <istream>
#include <sstream>

#include "png.h"

namespace sim {
namespace {

constexpr uint64_t kMs = 1000;
constexpr uint64_t kTap = 60 * kMs;       // finger down for a click
constexpr uint64_t kGap = 100 * kMs;      // between clicks of a multi-click
constexpr uint64_t kSettle = 900 * kMs;   // > sequence window (550 ms)

bool parseDuration(const std::string& s, uint64_t& us) {
  char* end = nullptr;
  double v = std::strtod(s.c_str(), &end);
  if (end == s.c_str() || v < 0) return false;
  std::string unit = end;
  if (unit.empty() || unit == "ms") us = (uint64_t)(v * kMs);
  else if (unit == "s") us = (uint64_t)(v * 1000 * kMs);
  else return false;
  return true;
}

}  // namespace

bool ScriptFrontend::load(std::istream& in, std::string& err) {
  uint64_t t = 0;
  std::string line;
  int lineNo = 0;
  auto edge = [&](Kind k) { evs_.push_back({t, k, ""}); };
  auto clicks = [&](int n) {
    for (int i = 0; i < n; i++) {
      if (i) t += kGap;
      edge(EdgeDown); t += kTap; edge(EdgeUp);
    }
  };
  auto hold = [&](uint64_t d) { edge(EdgeDown); t += d; edge(EdgeUp); };

  while (std::getline(in, line)) {
    lineNo++;
    size_t hash = line.find('#');
    if (hash != std::string::npos) line.erase(hash);
    std::istringstream ls(line);
    std::string cmd, arg;
    if (!(ls >> cmd)) continue;
    std::getline(ls >> std::ws, arg);
    while (!arg.empty() && std::isspace((unsigned char)arg.back())) arg.pop_back();
    uint64_t d = 0;
    if (cmd == "short") { clicks(1); t += kSettle; }
    else if (cmd == "double") { clicks(2); t += kSettle; }
    else if (cmd == "triple") { clicks(3); t += kSettle; }
    else if (cmd == "quad") { clicks(4); t += kSettle; }
    else if (cmd == "long") { hold(1000 * kMs); t += kSettle; }
    else if (cmd == "verylong") { hold(2300 * kMs); t += kSettle; }
    else if (cmd == "clickhold") { clicks(1); t += kGap; hold(1000 * kMs); t += kSettle; }
    else if (cmd == "down") edge(EdgeDown);
    else if (cmd == "up") edge(EdgeUp);
    else if (cmd == "hold" && parseDuration(arg, d)) hold(d);
    else if (cmd == "wait" && parseDuration(arg, d)) t += d;
    else if (cmd == "shot" && !arg.empty()) evs_.push_back({t, Shot, arg});
    else if (cmd == "boot") evs_.push_back({t, Boot, ""});
    else if (cmd == "realtime" && parseDuration(arg, d)) { evs_.push_back({t, Realtime, std::to_string(d)}); t += d; }
    else {
      err = "line " + std::to_string(lineNo) + ": cannot parse '" + line + "'";
      return false;
    }
  }
  // Let the last action play out before ending.
  evs_.push_back({t + 200 * kMs, End, ""});
  return true;
}

void ScriptFrontend::setClock(uint64_t us) {
  // Script times are relative to the start; keep them that way.
  for (size_t i = next_; i < evs_.size(); i++) evs_[i].t += us - now_;
  now_ = start_ = us;
}

void ScriptFrontend::advanceTo(uint64_t t) {
  if (t <= now_) return;
  if (now_ < rtEnd_) {
    uint64_t r = std::min(t, rtEnd_);
    std::this_thread::sleep_until(rtWall_ + std::chrono::microseconds(r - rtBase_));
    now_ = r;
  }
  if (t > now_) now_ = t;
}

bool ScriptFrontend::wait(uint64_t until, Edge& e) {
  for (;;) {
    bool due = next_ < evs_.size() && evs_[next_].t <= until;
    advanceTo(due ? evs_[next_].t : until);
    if (!due) return false;
    const Ev ev = evs_[next_++];
    switch (ev.kind) {
      case EdgeDown:
      case EdgeUp:
        e = {now_, ev.kind == EdgeDown};
        return true;
      case Shot:
        if (writeFramePng(ev.arg, lastFrame(), scale_, true))
          std::fprintf(stderr, "[sim %8.3fs] shot %s\n", (now_ - start_) / 1e6, ev.arg.c_str());
        else
          std::fprintf(stderr, "[sim] cannot write %s\n", ev.arg.c_str());
        break;
      case Boot:
        std::fprintf(stderr, "[sim %8.3fs] power cycle\n", (now_ - start_) / 1e6);
        throw Restart();
      case Realtime:
        rtBase_ = now_;
        rtEnd_ = now_ + std::stoull(ev.arg);
        rtWall_ = std::chrono::steady_clock::now();
        std::fprintf(stderr, "[sim %8.3fs] running in real time for %.1f s\n", (now_ - start_) / 1e6, (rtEnd_ - now_) / 1e6);
        break;
      case End:
        throw Quit();
    }
  }
}

bool ScriptFrontend::poll(Edge& e) {
  // Every millis() poll costs a little simulated time, so busy-wait loops
  // in the firmware terminate.
  return wait(now_ + 20, e);
}

void ScriptFrontend::present(const uint8_t* ink, bool full) {
  frameNo_++;
  std::fprintf(stderr, "[sim %8.3fs] frame %d (%s refresh)\n", (now_ - start_) / 1e6, frameNo_, full ? "full" : "fast");
  if (!framesDir_.empty()) {
    char name[64];
    std::snprintf(name, sizeof name, "/frame-%04d-%s.png", frameNo_, full ? "full" : "fast");
    writeFramePng(framesDir_ + name, ink, scale_, true);
  }
}

}  // namespace sim
