#include "src/web/api.h"

#include "src/config.h"
#include "src/state.h"
#include "src/storage/book_metadata.h"
#include "src/storage/click_timings.h"
#include "src/storage/library_menu_order.h"
#include "src/storage/preferences_store.h"
#include "src/storage/wifi_creds.h"
#include "src/ui/bookmark_settings.h"
#include "src/ui/font.h"
#include "src/ui/header_title.h"
#include "src/ui/icons.h"
#include "src/ui/lock.h"
#include "src/ui/reader.h"                // g_bookview, findPageForOffset, renderCurrentPage
#include "src/ui/reader_actions.h"        // ButtonAction + Gestures
#include "src/ui/screen.h"
#include "src/ui/screen_settings.h"
#include "src/ui/screens/reader_screen.h" // g_readerScreen
#include "src/ui/sleep.h"
#include "src/ui/statusbar.h"
#include "src/ui/widgets.h"               // forceNextMenuFrameFull

// GET/POST /api/settings — every preference the classic /settings page
// edits. POST takes any subset of the GET keys; the whole body is validated
// before anything is persisted, then the response repeats the GET document.

namespace {

// JSON keys in ClickTimings::timingSettings() order.
const char *const kTimingKeys[] = {"gap", "sequence", "long", "veryLong", "debounce"};

struct GestureField {
  const char *key;
  ButtonAction (*get)();
  void (*set)(ButtonAction);
};
const GestureField kGestures[] = {
    {"short", Gestures::actionShort, Gestures::setActionShort},
    {"double", Gestures::actionDouble, Gestures::setActionDouble},
    {"triple", Gestures::actionTriple, Gestures::setActionTriple},
    {"quad", Gestures::actionQuad, Gestures::setActionQuad},
    {"long", Gestures::actionLong, Gestures::setActionLong},
    {"extraLong", Gestures::actionExtraLong, Gestures::setActionExtraLong},
    {"clickHold", Gestures::actionClickHold, Gestures::setActionClickHold},
};
constexpr size_t kGestureCount = sizeof(kGestures) / sizeof(kGestures[0]);

void fillSettings(JsonDocument &doc) {
  doc["ok"] = true;
  doc["language"] = Language::currentCode();
  doc["headerTitle"] = HeaderTitle::current();
  doc["headerTitleDefault"] = LIB_HEADER_TITLE;
  doc["flipScreen"] = ScreenSettings::isScreenFlipped();
  doc["sleepIcon"] = Icons::sleepIconEnabled();
  doc["batteryIndicators"] = ScreenSettings::batteryIndicatorsEnabled();

  LibraryEntryType order[LibraryMenuOrder::kMaxSystemEntries];
  const int count = LibraryMenuOrder::copyEntries(order, LibraryMenuOrder::kMaxSystemEntries);
  JsonArray menu = doc["libraryMenu"].to<JsonArray>();
  for (int i = 0; i < count; ++i)
    menu.add((int)order[i]);

  doc["fontSize"] = Font::currentBodySize();
  doc["lineGap"] = Font::currentLineGap();
  doc["bionic"] = Font::bionicEnabled();
  doc["halfParagraphGaps"] = Font::halfParagraphGapsEnabled();
  doc["sleepTimeout"] = Sleep::idleTimeoutSecs();
  doc["noScreensaver"] = Sleep::noScreensaver();
  doc["lockOnSleep"] = Sleep::lockOnSleep();

  JsonObject buttons = doc["buttons"].to<JsonObject>();
  for (const auto &g : kGestures)
    buttons[g.key] = (int)g.get();
  doc["legacyControls"] = Gestures::legacyControlsOn();

  JsonObject timings = doc["timings"].to<JsonObject>();
  const ClickTimings::TimingSettingSpec *specs = ClickTimings::timingSettings();
  for (uint8_t i = 0; i < ClickTimings::timingSettingsCount(); ++i) {
    JsonObject t = timings[kTimingKeys[i]].to<JsonObject>();
    t["value"] = specs[i].current();
    t["default"] = specs[i].defaultValue;
    t["min"] = specs[i].minValue();
    t["max"] = specs[i].maxValue();
  }

  JsonObject wifi = doc["wifi"].to<JsonObject>();
  wifi["ssid"] = WifiCreds::ssid();
  // The stored password is never sent back to a browser.
  wifi["hasPassword"] = WifiCreds::pass().length() > 0;

  doc["statusbar"] = (int)Statusbar::mode();
  doc["lockIcon"] = Lock::iconEnabled();
  doc["bookmarkToggle"] = BookmarkSettings::toggleEnabled();
}

void handleGet() {
  JsonDocument doc;
  fillSettings(doc);
  sendJson(200, doc);
}

bool isBool(JsonVariantConst v) { return v.is<bool>(); }

// Rejects a body before any setter runs, so one bad field never leaves
// the device half-updated.
bool validate(JsonObjectConst body) {
  if (!body["language"].isNull()) {
    const char *code = body["language"] | "";
    bool known = false;
    for (size_t i = 0; i < Language::count(); ++i)
      known = known || strcmp(code, Language::codeAt(i)) == 0;
    if (!known) {
      sendJsonError(400, D_LANGUAGE_INVALID, "language_invalid");
      return false;
    }
  }
  if (!body["statusbar"].isNull()) {
    const int mode = body["statusbar"] | -1;
    if (!body["statusbar"].is<int>() || mode < 0 || mode > 2) {
      sendJsonError(400, D_WEB_SETTINGS_INVALID, "statusbar_invalid");
      return false;
    }
  }
  if (!body["headerTitle"].isNull() && !body["headerTitle"].is<const char *>()) {
    sendJsonError(400, D_WEB_SETTINGS_INVALID, "settings_invalid");
    return false;
  }
  for (const char *key : {"fontSize", "lineGap", "sleepTimeout"}) {
    if (!body[key].isNull() && !body[key].is<int>()) {
      sendJsonError(400, D_WEB_SETTINGS_INVALID, "settings_invalid");
      return false;
    }
  }
  for (const char *key : {"flipScreen", "sleepIcon", "batteryIndicators", "bionic",
                          "halfParagraphGaps", "noScreensaver", "lockOnSleep",
                          "legacyControls", "lockIcon", "bookmarkToggle", "libraryMenuReset"}) {
    if (!body[key].isNull() && !isBool(body[key])) {
      sendJsonError(400, D_WEB_SETTINGS_INVALID, "settings_invalid");
      return false;
    }
  }
  if (!body["libraryMenu"].isNull() && !body["libraryMenu"].is<JsonArrayConst>()) {
    sendJsonError(400, D_WEB_SETTINGS_INVALID, "settings_invalid");
    return false;
  }
  JsonObjectConst buttons = body["buttons"];
  if (!body["buttons"].isNull()) {
    if (buttons.isNull()) {
      sendJsonError(400, D_WEB_SETTINGS_INVALID, "settings_invalid");
      return false;
    }
    // The merged bindings must keep Next, Home and Menu reachable.
    bool hasNext = false, hasHome = false, hasMenu = false;
    for (const auto &g : kGestures) {
      const int action = buttons[g.key].isNull() ? (int)g.get() : (buttons[g.key] | -1);
      if (action < ACTION_NONE || action > ACTION_ROTATE) {
        sendJsonError(400, D_WEB_SETTINGS_INVALID, "settings_invalid");
        return false;
      }
      hasNext = hasNext || action == ACTION_NEXT;
      hasHome = hasHome || action == ACTION_HOME;
      hasMenu = hasMenu || action == ACTION_MENU;
    }
    if (!hasNext || !hasHome || !hasMenu) {
      sendJsonError(400, D_WEB_MISSING_REQUIRED_BUTTON_MSG, "buttons_invalid");
      return false;
    }
  }
  if (!body["timings"].isNull() && !body["timings"].is<JsonObjectConst>()) {
    sendJsonError(400, D_WEB_SETTINGS_INVALID, "settings_invalid");
    return false;
  }
  if (!body["wifi"].isNull() && !body["wifi"].is<JsonObjectConst>()) {
    sendJsonError(400, D_WEB_SETTINGS_INVALID, "settings_invalid");
    return false;
  }
  return true;
}

// Reading geometry changes: returns true when pagination must be redone.
bool applyReading(JsonObjectConst body) {
  bool layoutChanged = false;
  if (body["fontSize"].is<int>() && body["fontSize"].as<int>() != Font::currentBodySize()) {
    Font::setBodySize(body["fontSize"].as<int>());
    layoutChanged = true;
  }
  if (body["lineGap"].is<int>() && body["lineGap"].as<int>() != Font::currentLineGap()) {
    Font::setLineGap(body["lineGap"].as<int>());
    layoutChanged = true;
  }
  if (isBool(body["bionic"]) && body["bionic"].as<bool>() != Font::bionicEnabled()) {
    Font::setBionic(body["bionic"].as<bool>());
    layoutChanged = true;
  }
  if (isBool(body["halfParagraphGaps"]) &&
      body["halfParagraphGaps"].as<bool>() != Font::halfParagraphGapsEnabled()) {
    Font::setHalfParagraphGaps(body["halfParagraphGaps"].as<bool>());
    layoutChanged = true;
  }
  if (body["sleepTimeout"].is<int>() && body["sleepTimeout"].as<int>() != Sleep::idleTimeoutSecs())
    Sleep::setIdleTimeout(body["sleepTimeout"].as<int>());
  return layoutChanged;
}

void applyRest(JsonObjectConst body) {
  if (isBool(body["noScreensaver"]) && body["noScreensaver"].as<bool>() != Sleep::noScreensaver())
    Sleep::setNoScreensaver(body["noScreensaver"].as<bool>());
  if (isBool(body["lockOnSleep"]) && body["lockOnSleep"].as<bool>() != Sleep::lockOnSleep())
    Sleep::setLockOnSleep(body["lockOnSleep"].as<bool>());
  if (isBool(body["sleepIcon"]) && body["sleepIcon"].as<bool>() != Icons::sleepIconEnabled())
    Icons::setSleepIconEnabled(body["sleepIcon"].as<bool>());
  if (isBool(body["batteryIndicators"]))
    ScreenSettings::setBatteryIndicatorsEnabled(body["batteryIndicators"].as<bool>());
  if (isBool(body["flipScreen"]))
    ScreenSettings::setScreenRotation(body["flipScreen"].as<bool>());

  if (body["headerTitle"].is<const char *>()) {
    String title = body["headerTitle"].as<const char *>();
    title.trim();
    if (title.length() == 0)
      HeaderTitle::resetToDefault();
    else
      HeaderTitle::set(title.c_str());
  }

  if (body["libraryMenuReset"].is<bool>() && body["libraryMenuReset"].as<bool>()) {
    LibraryMenuOrder::resetToDefaults();
  } else if (body["libraryMenu"].is<JsonArrayConst>()) {
    LibraryEntryType entries[LibraryMenuOrder::kMaxSystemEntries];
    int entryCount = 0;
    for (JsonVariantConst v : body["libraryMenu"].as<JsonArrayConst>()) {
      if (entryCount >= LibraryMenuOrder::kMaxSystemEntries || !v.is<int>())
        continue;
      const LibraryEntryType type = (LibraryEntryType)v.as<int>();
      if (!isValidLibEntry(type))
        continue;
      bool duplicate = false;
      for (int j = 0; j < entryCount; ++j)
        duplicate = duplicate || entries[j] == type;
      if (!duplicate)
        entries[entryCount++] = type;
    }
    LibraryMenuOrder::setEntries(entries, entryCount);
  }

  JsonObjectConst buttons = body["buttons"];
  if (!buttons.isNull()) {
    for (const auto &g : kGestures)
      if (buttons[g.key].is<int>())
        g.set((ButtonAction)buttons[g.key].as<int>());
  }
  if (isBool(body["legacyControls"]))
    Gestures::setLegacyControls(body["legacyControls"].as<bool>());

  JsonObjectConst timings = body["timings"];
  if (!timings.isNull()) {
    const ClickTimings::TimingSettingSpec *specs = ClickTimings::timingSettings();
    for (JsonPairConst pair : timings) {
      for (uint8_t i = 0; i < ClickTimings::timingSettingsCount(); ++i) {
        if (strcmp(pair.key().c_str(), kTimingKeys[i]) != 0)
          continue;
        if (pair.value().is<long>()) {
          // Negative input lands on the minimum rather than wrapping to max.
          const long raw = pair.value().as<long>();
          specs[i].set(raw < 0 ? 0u : (uint32_t)raw);
        } else if (pair.value().isNull()) {
          specs[i].reset(); // explicit null restores the default
        }
      }
    }
  }

  JsonObjectConst wifi = body["wifi"];
  if (!wifi.isNull()) {
    String ssid = wifi["ssid"] | "";
    ssid.trim();
    if (ssid.length() == 0) {
      WifiCreds::clear();
    } else {
      // An empty password keeps the stored one only for the same network.
      String pass = wifi["password"] | "";
      if (pass.isEmpty() && ssid == WifiCreds::ssid())
        pass = WifiCreds::pass();
      WifiCreds::save(ssid, pass);
    }
  }

  if (isBool(body["lockIcon"]))
    Lock::setIconEnabled(body["lockIcon"].as<bool>());
  if (isBool(body["bookmarkToggle"]))
    BookmarkSettings::setToggleEnabled(body["bookmarkToggle"].as<bool>());
}

void handlePost() {
  JsonDocument doc;
  if (!readJsonBody(doc))
    return;
  JsonObjectConst body = doc.as<JsonObjectConst>();
  if (!validate(body))
    return;

  bool redraw = false;
  if (body["language"].is<const char *>() &&
      strcmp(body["language"].as<const char *>(), Language::currentCode()) != 0) {
    if (!Language::setLanguage(body["language"].as<const char *>())) {
      sendJsonError(400, D_LANGUAGE_INVALID, "language_invalid");
      return;
    }
    redraw = true;
  }
  if (body["statusbar"].is<int>() && body["statusbar"].as<int>() != (int)Statusbar::mode()) {
    Statusbar::setMode(Statusbar::Mode(body["statusbar"].as<int>()));
    redraw = true;
  }

  // Snapshot the reader's byte position so a new layout re-lands on it.
  const bool readerActive = (g_currentScreen == &g_readerScreen) && g_bookview.book.isOpen();
  uint32_t savedByte = 0;
  if (readerActive && g_bookview.pages.contains(g_bookview.cursor.pageIndex))
    savedByte = g_bookview.pages.offsetAt(g_bookview.cursor.pageIndex);

  const bool layoutChanged = applyReading(body);
  applyRest(body);

  if (readerActive && layoutChanged) {
    g_bookview.pages.reset();
    int newPage = findPageForOffset(savedByte);
    if (newPage < 0)
      newPage = 0;
    g_bookview.cursor.pageIndex = newPage;
    g_bookview.cursor.pageTurnsSinceFull = 0;
    PreferencesStore kv(prefs);
    saveSavedPage(kv, g_bookview.book.key(), newPage);
    renderCurrentPage();
  } else if (redraw) {
    forceNextMenuFrameFull();
    if (g_currentScreen)
      g_currentScreen->draw();
  }

  JsonDocument out;
  fillSettings(out);
  sendJson(200, out);
}

} // namespace

void registerSettingsApiRoutes() {
  server.on("/api/settings", HTTP_GET, handleGet);
  server.on("/api/settings", HTTP_POST, handlePost);
}
