// Interactive front end: an SDL window that shows the panel, driven by the
// wall clock. Everything runs on the main thread: the firmware yields to us
// whenever it calls delay(), millis() or sleeps, and we pump events then.
#include "sdl_frontend.h"

#include <SDL.h>

#include <chrono>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <deque>
#include <string>

#include "png.h"

namespace sim {
namespace {

constexpr int kBezel = 20;
// E-ink paper and ink, roughly.
constexpr uint32_t kPaper = 0xE9E7E0, kInk = 0x1E1E1E, kBody = 0x2A2C30, kLed = 0x6FCF6F;

class SdlFrontend : public Frontend {
public:
  SdlFrontend(int scale, bool flash, std::string fsRoot)
    : scale_(scale), flash_(flash), fsRoot_(std::move(fsRoot)) {
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    w_ = kPanelW * scale_ + 2 * kBezel;
    h_ = kPanelH * scale_ + 2 * kBezel;
    win_ = SDL_CreateWindow("Pala One (sim)", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w_, h_,
                            SDL_WINDOW_ALLOW_HIGHDPI);
    ren_ = SDL_CreateRenderer(win_, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_RenderSetLogicalSize(ren_, w_, h_);
    tex_ = SDL_CreateTexture(ren_, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING, kPanelW, kPanelH);
    SDL_EventState(SDL_DROPFILE, SDL_ENABLE);
    t0_ = std::chrono::steady_clock::now();
    std::memset(frame_, 0, sizeof frame_);
    draw();
  }
  ~SdlFrontend() override {
    SDL_DestroyTexture(tex_);
    SDL_DestroyRenderer(ren_);
    SDL_DestroyWindow(win_);
    SDL_Quit();
  }

  uint64_t now() override { return base_ + skip_ + wall(); }
  void setClock(uint64_t us) override { base_ = us - wall() - skip_; }
  bool closing() override { return closing_; }

  bool wait(uint64_t until, Edge& e) override {
    if (closing_) {
      // Window is gone: let time jump so the firmware's idle timeout puts
      // it to sleep now rather than in two minutes.
      uint64_t n = now();
      if (until > n) skip_ += until - n;
      if (skip_ - closeSkip_ > kCloseMaxSkipUs || wall() - closeWall_ > kCloseMaxWallUs) {
        std::fprintf(stderr, "[sim] the device did not go to sleep; quitting without saving its sleep state\n");
        throw Quit();
      }
      return false;
    }
    for (;;) {
      pump(false);
      if (!edges_.empty()) {
        e = edges_.front();
        edges_.pop_front();
        return true;
      }
      uint64_t n = now();
      if (n >= until) return false;
      uint64_t left = (until - n) / 1000;
      SDL_Event ev;
      if (SDL_WaitEventTimeout(&ev, (int)std::min<uint64_t>(left ? left : 1, 16))) handle(ev);
    }
  }

  bool poll(Edge& e) override {
    if (closing_) { skip_ += 1000; return false; }
    uint64_t n = now();
    if (n - lastPump_ > 5000) pump(true);
    if (edges_.empty()) return false;
    e = edges_.front();
    edges_.pop_front();
    return true;
  }

  void present(const uint8_t* ink, bool full) override {
    if (closing_) return;
    if (full && flash_) {
      // A full refresh drives every pixel black then white before the image.
      std::memset(frame_, 1, sizeof frame_);
      draw();
      holdFor(120);
      std::memset(frame_, 0, sizeof frame_);
      draw();
      holdFor(120);
    }
    std::memcpy(frame_, ink, sizeof frame_);
    frames_++;
    (full ? full_ : fast_)++;
    draw();
  }

  void onState(const char* s) override {
    if (state_ == s) return;
    state_ = s;
    title();
  }

private:
  uint64_t wall() {
    return (uint64_t)std::chrono::duration_cast<std::chrono::microseconds>(
               std::chrono::steady_clock::now() - t0_).count();
  }

  void close() {
    if (closing_) return;
    closing_ = true;
    closeWall_ = wall();
    closeSkip_ = skip_;
    btn_ = false;
    edges_.clear();
    SDL_HideWindow(win_);
    std::fprintf(stderr, "[sim] closing: letting the device fall asleep so the next start resumes it\n");
  }

  // Let real time pass while keeping input and the window alive.
  void holdFor(int ms) {
    uint64_t until = now() + (uint64_t)ms * 1000;
    while (now() < until) {
      SDL_Event ev;
      if (SDL_WaitEventTimeout(&ev, 5)) handle(ev);
    }
  }

  void pump(bool) {
    lastPump_ = now();
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) handle(ev);
  }

  void setButton(bool down) {
    if (down == btn_) return;
    btn_ = down;
    edges_.push_back({now(), down});
    draw();
  }

  void handle(const SDL_Event& ev) {
    switch (ev.type) {
      case SDL_QUIT:
        close();
        break;
      case SDL_KEYDOWN:
        if (ev.key.repeat) break;
        switch (ev.key.keysym.sym) {
          case SDLK_SPACE: case SDLK_RETURN: case SDLK_DOWN: setButton(true); break;
          case SDLK_ESCAPE: case SDLK_q: close(); break;
          case SDLK_r: rotate_ = !rotate_; draw(); break;
          case SDLK_s: screenshot(); break;
          case SDLK_b: requestPowerCycle(); break;
          case SDLK_h: help(); break;
        }
        break;
      case SDL_KEYUP:
        if (ev.key.keysym.sym == SDLK_SPACE || ev.key.keysym.sym == SDLK_RETURN ||
            ev.key.keysym.sym == SDLK_DOWN)
          setButton(false);
        break;
      case SDL_MOUSEBUTTONDOWN:
        if (ev.button.button == SDL_BUTTON_LEFT) setButton(true);
        break;
      case SDL_MOUSEBUTTONUP:
        if (ev.button.button == SDL_BUTTON_LEFT) setButton(false);
        break;
      case SDL_DROPFILE:
        dropBook(ev.drop.file);
        SDL_free(ev.drop.file);
        break;
      case SDL_WINDOWEVENT:
        draw();
        break;
    }
  }

  void dropBook(const char* src) {
    std::string s = src, name = s.substr(s.find_last_of('/') + 1);
    std::string dst = fsRoot_ + "/books/" + name;
    FILE* in = std::fopen(src, "rb");
    FILE* out = in ? std::fopen(dst.c_str(), "wb") : nullptr;
    if (in && out) {
      char buf[65536];
      size_t n;
      while ((n = std::fread(buf, 1, sizeof buf, in)) > 0) std::fwrite(buf, 1, n, out);
      std::fprintf(stderr, "[sim] copied %s to /books/. The library rescans on boot: press B.\n", name.c_str());
    }
    if (in) std::fclose(in);
    if (out) std::fclose(out);
  }

  void screenshot() {
    char name[64];
    std::time_t t = std::time(nullptr);
    std::strftime(name, sizeof name, "pala-%Y%m%d-%H%M%S.png", std::localtime(&t));
    if (writeFramePng(name, frame_, 3, rotate_))
      std::fprintf(stderr, "[sim] saved %s\n", name);
  }

  void help() {
    std::fprintf(stderr,
                 "[sim] space / enter / mouse: the button (hold it to hold)\n"
                 "      b: power cycle    r: rotate view    s: screenshot    q: quit\n"
                 "      drop a .txt/.md on the window to copy it into /books/\n");
  }

  void title() {
    char t[160];
    std::snprintf(t, sizeof t, "Pala One (sim) - %s - refreshes: %u full, %u fast", state_.c_str(), full_, fast_);
    SDL_SetWindowTitle(win_, t);
  }

  void draw() {
    uint32_t* px;
    int pitch;
    SDL_LockTexture(tex_, nullptr, (void**)&px, &pitch);
    for (int y = 0; y < kPanelH; y++)
      for (int x = 0; x < kPanelW; x++) {
        // The firmware draws rotated 180° for the panel's mounting; undo it
        // so the picture is the way up the reader holds the device.
        int sx = rotate_ ? kPanelW - 1 - x : x, sy = rotate_ ? kPanelH - 1 - y : y;
        px[y * (pitch / 4) + x] = frame_[sy * kPanelW + sx] ? kInk : kPaper;
      }
    SDL_UnlockTexture(tex_);
    auto rgb = [&](uint32_t c) { SDL_SetRenderDrawColor(ren_, c >> 16, (c >> 8) & 255, c & 255, 255); };
    rgb(kBody);
    SDL_RenderClear(ren_);
    SDL_Rect dst{kBezel, kBezel, kPanelW * scale_, kPanelH * scale_};
    SDL_RenderCopy(ren_, tex_, nullptr, &dst);
    // Button indicator in the bezel.
    rgb(btn_ ? kLed : 0x44464B);
    SDL_Rect led{w_ - kBezel + 6, h_ / 2 - 12, 8, 24};
    SDL_RenderFillRect(ren_, &led);
    SDL_RenderPresent(ren_);
    title();
  }

  int scale_;
  bool flash_;
  std::string fsRoot_;
  int w_ = 0, h_ = 0;
  SDL_Window* win_ = nullptr;
  SDL_Renderer* ren_ = nullptr;
  SDL_Texture* tex_ = nullptr;
  std::chrono::steady_clock::time_point t0_;
  uint64_t base_ = 0, skip_ = 0;
  bool closing_ = false;
  uint64_t closeWall_ = 0, closeSkip_ = 0;
  static constexpr uint64_t kCloseMaxSkipUs = 2ull * 3600 * 1000000;  // 2 h of device time
  static constexpr uint64_t kCloseMaxWallUs = 5ull * 1000000;         // 5 s of ours
  uint64_t lastPump_ = 0;
  std::deque<Edge> edges_;
  bool btn_ = false;
  bool rotate_ = true;
  uint8_t frame_[kPanelW * kPanelH];
  uint32_t frames_ = 0, full_ = 0, fast_ = 0;
  std::string state_ = "booting";
};

}  // namespace

Frontend* makeSdlFrontend(int scale, bool flash, const std::string& fsRoot) {
  return new SdlFrontend(scale, flash, fsRoot);
}

}  // namespace sim
