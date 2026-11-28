// pala_sim: runs the Pala One firmware on the host.
//
// The firmware is a loadable module (pala_fw.so). Each simulated boot loads a
// fresh copy, so every global starts from its initializer as after a real
// reset; the RTC_DATA_ATTR section is carried across deep sleeps, as the
// ESP32's RTC slow memory is.
#include <dlfcn.h>
#include <sys/stat.h>

#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#if defined(__APPLE__)
#include <mach-o/dyld.h>
#include <mach-o/getsect.h>
#endif

#include "device.h"
#include "script_frontend.h"
#if PALA_SIM_HAVE_SDL
#include "sdl_frontend.h"
#endif

namespace {

struct Firmware {
  void* handle = nullptr;
  void (*setup)() = nullptr;
  void (*loop)() = nullptr;
};

std::string g_modulePath = PALA_FW_MODULE;

uint8_t* rtcSection(void* handle, size_t& size) {
  size = 0;
#if defined(__APPLE__)
  Dl_info info;
  void* sym = dlsym(handle, "_Z5setupv");
  if (!sym || !dladdr(sym, &info)) return nullptr;
  unsigned long sz = 0;
  uint8_t* p = getsectiondata((const struct mach_header_64*)info.dli_fbase, "__DATA", "__rtc_data", &sz);
  size = sz;
  return p;
#else
  auto fn = (uint8_t * (*)(size_t*)) dlsym(handle, "sim_rtc_section");
  return fn ? fn(&size) : nullptr;
#endif
}

Firmware load(const std::vector<uint8_t>* rtc) {
  Firmware fw;
  fw.handle = dlopen(g_modulePath.c_str(), RTLD_NOW | RTLD_LOCAL);
  if (!fw.handle) {
    std::fprintf(stderr, "pala_sim: cannot load firmware: %s\n", dlerror());
    std::exit(1);
  }
  fw.setup = (void (*)())dlsym(fw.handle, "_Z5setupv");
  fw.loop = (void (*)())dlsym(fw.handle, "_Z4loopv");
  if (!fw.setup || !fw.loop) {
    std::fprintf(stderr, "pala_sim: setup()/loop() not found in %s\n", g_modulePath.c_str());
    std::exit(1);
  }
  if (rtc) {
    size_t n;
    uint8_t* p = rtcSection(fw.handle, n);
    if (p && n == rtc->size()) std::memcpy(p, rtc->data(), n);
  }
  return fw;
}

void unload(Firmware& fw, std::vector<uint8_t>* keepRtc) {
  if (keepRtc) {
    size_t n;
    uint8_t* p = rtcSection(fw.handle, n);
    if (p) keepRtc->assign(p, p + n);
    else keepRtc->clear();
    std::fprintf(stderr, "[sim] deep sleep: %zu bytes of RTC memory kept\n", keepRtc->size());
  }
  sim::detachFirmware();
  dlclose(fw.handle);
  static bool warned = false;
  if (!warned && dlopen(g_modulePath.c_str(), RTLD_NOW | RTLD_NOLOAD)) {
    warned = true;
    std::fprintf(stderr, "pala_sim: warning: firmware module stayed loaded; globals will not reset on boot\n");
  }
  fw = Firmware();
}

// A device left asleep when the sim quit: the RTC clock and memory, and what
// the panel showed. The next interactive start resumes it (press to wake).
constexpr char kSleepMagic[8] = {'P', 'A', 'L', 'A', 'S', 'L', 'P', '1'};

struct SavedSleep {
  uint64_t rtcUs = 0;
  std::vector<uint8_t> rtc;
  std::vector<uint8_t> panel;
};

void saveSleep(const std::string& path, uint64_t rtcUs, const std::vector<uint8_t>& rtc) {
  std::ofstream f(path, std::ios::binary);
  uint64_t wall = (uint64_t)std::time(nullptr);
  uint32_t n = (uint32_t)rtc.size();
  f.write(kSleepMagic, sizeof kSleepMagic);
  f.write((const char*)&rtcUs, 8);
  f.write((const char*)&wall, 8);
  f.write((const char*)&n, 4);
  f.write((const char*)rtc.data(), n);
  f.write((const char*)sim::lastFrame(), sim::kPanelW * sim::kPanelH);
  std::fprintf(stderr, "[sim] device is asleep; saved to %s. Next start resumes it.\n", path.c_str());
}

bool loadSleep(const std::string& path, SavedSleep& s) {
  std::ifstream f(path, std::ios::binary);
  char magic[8];
  uint64_t wall = 0;
  uint32_t n = 0;
  if (!f.read(magic, 8) || std::memcmp(magic, kSleepMagic, 8) != 0) return false;
  if (!f.read((char*)&s.rtcUs, 8) || !f.read((char*)&wall, 8) || !f.read((char*)&n, 4) || n > (1u << 20)) return false;
  s.rtc.resize(n);
  s.panel.resize(sim::kPanelW * sim::kPanelH);
  if (!f.read((char*)s.rtc.data(), n) || !f.read((char*)s.panel.data(), s.panel.size())) return false;
  // The RTC kept counting while the sim was not running.
  uint64_t now = (uint64_t)std::time(nullptr);
  if (now > wall) s.rtcUs += (now - wall) * 1000000ull;
  return true;
}

// A new device comes with the books in sim/books/, so there is something
// to read right away.
void seedBooks(const std::string& from, const std::string& to) {
  std::error_code ec;
  for (const auto& e : std::filesystem::directory_iterator(from, ec)) {
    if (!e.is_regular_file() || e.path().filename().string()[0] == '.') continue;
    std::filesystem::copy_file(e.path(), to + "/" + e.path().filename().string(),
                               std::filesystem::copy_options::skip_existing, ec);
    std::fprintf(stderr, "[sim] new device: added /books/%s\n", e.path().filename().c_str());
  }
}

void mkdirs(const std::string& p) {
  for (size_t i = 1; i <= p.size(); i++)
    if (i == p.size() || p[i] == '/') ::mkdir(p.substr(0, i).c_str(), 0755);
}

void usage() {
  std::fprintf(stderr,
    "usage: pala_sim [options]\n"
    "  --data DIR        device storage (default: sim/data). DIR/fs is LittleFS,\n"
    "                    DIR/nvs holds Preferences. Put books in DIR/fs/books/.\n"
    "  --script FILE     headless: drive the button from FILE ('-' = stdin)\n"
    "  --frames DIR      headless: save every panel update as a PNG\n"
    "  --scale N         window / PNG scale (default 3)\n"
    "  --refresh-ms F,P  time a full / fast refresh blocks update() (default 0,0)\n"
    "  --no-flash        window: skip the full-refresh flash\n"
    "  --http-port N     port for the device's web pages (default 8080)\n"
    "  --http-public     serve them on all interfaces, not just localhost\n"
    "  --battery-mv MV   ADC reading after the divider (default 1990, ~70%%)\n"
    "  --reset           wipe the device storage first (factory state + seed books)\n"
    "  --resume          headless: start from the saved sleeping device instead\n"
    "                    of power-on (the window always resumes)\n"
    "  --no-seed         don't put the books from sim/books/ on a fresh device\n"
    "  --fw PATH         firmware module (default: the one built with this runner)\n"
    "  --quiet           hide the firmware's Serial output\n");
}

}  // namespace

int main(int argc, char** argv) {
  sim::Options opt;
  std::string data = PALA_SIM_DEFAULT_DATA, script, frames;
  int scale = 3;
  bool flash = true;
  bool reset = false, seed = true, resume = false;
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    auto val = [&]() -> std::string {
      if (i + 1 >= argc) { usage(); std::exit(2); }
      return argv[++i];
    };
    if (a == "--data") data = val();
    else if (a == "--script") script = val();
    else if (a == "--frames") frames = val();
    else if (a == "--scale") scale = std::max(1, std::atoi(val().c_str()));
    else if (a == "--refresh-ms") {
      std::string v = val();
      std::sscanf(v.c_str(), "%u,%u", &opt.fullRefreshMs, &opt.fastRefreshMs);
    }
    else if (a == "--no-flash") flash = false;
    else if (a == "--battery-mv") opt.batteryMv = (uint32_t)std::atoi(val().c_str());
    else if (a == "--fw") g_modulePath = val();
    else if (a == "--http-port") opt.httpPort = std::atoi(val().c_str());
    else if (a == "--http-public") opt.httpPublic = true;
    else if (a == "--reset") reset = true;
    else if (a == "--resume") resume = true;
    else if (a == "--no-seed") seed = false;
    else if (a == "--quiet") opt.quiet = true;
    else { usage(); return a == "-h" || a == "--help" ? 0 : 2; }
  }
  opt.fsRoot = data + "/fs";
  opt.nvsRoot = data + "/nvs";
  if (reset) {
    std::error_code ec;
    for (const char* p : {"/fs", "/nvs", "/deep-sleep.bin"}) std::filesystem::remove_all(data + p, ec);
    std::fprintf(stderr, "[sim] storage wiped: %s\n", data.c_str());
  }
  bool fresh = !std::filesystem::exists(opt.fsRoot);
  mkdirs(opt.fsRoot + "/books");
  mkdirs(opt.nvsRoot);
  if (fresh && seed) seedBooks(PALA_SIM_SEED_BOOKS, opt.fsRoot + "/books");

  sim::Frontend* fe = nullptr;
  sim::ScriptFrontend scriptFe;
  if (!script.empty()) {
    std::ifstream file;
    std::istream* in = &std::cin;
    if (script != "-") {
      file.open(script);
      if (!file) { std::fprintf(stderr, "pala_sim: cannot open %s\n", script.c_str()); return 1; }
      in = &file;
    }
    std::string err;
    if (!scriptFe.load(*in, err)) { std::fprintf(stderr, "pala_sim: %s: %s\n", script.c_str(), err.c_str()); return 1; }
    if (!frames.empty()) { mkdirs(frames); scriptFe.setFramesDir(frames); }
    scriptFe.setScale(scale);
    fe = &scriptFe;
  } else {
#if PALA_SIM_HAVE_SDL
    fe = sim::makeSdlFrontend(scale, flash, opt.fsRoot);
    std::fprintf(stderr, "[sim] space / mouse = button, b = power cycle, h = help\n");
#else
    std::fprintf(stderr, "pala_sim: built without SDL; use --script\n");
    return 2;
#endif
  }
  sim::configure(opt, fe);

  std::vector<uint8_t> rtc;
  sim::Wake cause = sim::Wake::PowerOn;
  bool asleep = false;
  const std::string sleepFile = data + "/deep-sleep.bin";
  Firmware fw;
  SavedSleep saved;
  if ((script.empty() || resume) && loadSleep(sleepFile, saved)) {
    // Resume where the last run left the device: asleep, screen showing.
    asleep = true;
    rtc = saved.rtc;
    fe->setClock(saved.rtcUs);
    sim::restorePanel(saved.panel.data());
    fe->onState("deep sleep");
    std::fprintf(stderr, "[sim] resuming a sleeping device: press the button to wake it (b = power cycle)\n");
  } else {
    // Nothing saved, or a script run: start from power-on, which clears
    // RTC memory.
    std::remove(sleepFile.c_str());
    fw = load(nullptr);
  }
  try {
    for (;;) {
      try {
        if (asleep) {
          // The panel keeps its last image. Wait for the button (ext0, LOW).
          sim::Edge e;
          while (!sim::buttonDown()) {
            if (fe->closing()) throw sim::Quit();
            if (fe->wait(fe->now() + 50000, e)) sim::applyEdge(e);
            sim::checkPowerCycle();
          }
          asleep = false;
          cause = sim::Wake::Ext0;
          std::remove(sleepFile.c_str());
          fw = load(&rtc);
        }
        sim::beginBoot(cause);
        fw.setup();
        for (;;) {
          fw.loop();
          // One pass of loop() is not free on the device either; also keeps
          // a loop that never sleeps from spinning without time passing.
          sim::sleepFor(500);
        }
      } catch (const sim::DeepSleep&) {
        unload(fw, &rtc);
        asleep = true;
        fe->onState("deep sleep");
      } catch (const sim::Restart&) {
        if (fw.handle) unload(fw, nullptr);
        std::remove(sleepFile.c_str());
        rtc.clear();
        asleep = false;
        cause = sim::Wake::PowerOn;
        fw = load(nullptr);
      }
    }
  } catch (const sim::Quit&) {
    // Asleep is the one state that survives: RTC memory and the panel.
    // Anything else ends like pulling the battery (storage stays).
    if (asleep) saveSleep(sleepFile, fe->now(), rtc);
  }
  const sim::Stats& s = sim::stats();
  std::fprintf(stderr, "[sim] %u boot(s), %u full and %u fast refreshes\n", s.boots, s.fullRefreshes, s.fastRefreshes);
  return 0;
}
