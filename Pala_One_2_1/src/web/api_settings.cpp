#include "src/web/api_settings.h"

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
#include "src/web/api.h"
#include "src/build_info.h"

// GET/POST /api/settings and shared settings helpers for /api/backup & /api/restore.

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

bool isBool(JsonVariantConst v) { return v.is<bool>(); }

bool failVal(String &errOut, const char *&codeOut, const char *msg, const char *code) {
  errOut = msg;
  codeOut = code;
  return false;
}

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

void applyWifiUpdate(JsonObjectConst wifi) {
  if (wifi.isNull())
    return;
  if (isBool(wifi["clear"]) && wifi["clear"].as<bool>()) {
    WifiCreds::clear();
    return;
  }
  if (wifi["remove"].is<const char *>()) {
    WifiCreds::remove(String(wifi["remove"].as<const char *>()));
    return;
  }
  if (wifi["add"].is<JsonObjectConst>()) {
    JsonObjectConst add = wifi["add"].as<JsonObjectConst>();
    String ssid = add["ssid"] | "";
    ssid.trim();
    if (ssid.length() == 0)
      return;
    String pass = add["password"] | "";
    if (pass.isEmpty()) {
      String kept;
      if (WifiCreds::findPass(ssid, kept))
        pass = kept;
    }
    WifiCreds::save(ssid, pass);
    return;
  }
  if (wifi["ssid"].is<const char *>()) {
    String ssid = wifi["ssid"] | "";
    ssid.trim();
    if (ssid.length() == 0) {
      WifiCreds::clear();
    } else {
      String pass = wifi["password"] | "";
      if (pass.isEmpty()) {
        String kept;
        if (WifiCreds::findPass(ssid, kept))
          pass = kept;
      }
      WifiCreds::save(ssid, pass);
    }
  }
}

void applyRest(JsonObjectConst body, bool includeWifi, bool &redrawOut) {
  if (isBool(body["noScreensaver"]) && body["noScreensaver"].as<bool>() != Sleep::noScreensaver())
    Sleep::setNoScreensaver(body["noScreensaver"].as<bool>());
  if (isBool(body["lockOnSleep"]) && body["lockOnSleep"].as<bool>() != Sleep::lockOnSleep())
    Sleep::setLockOnSleep(body["lockOnSleep"].as<bool>());
  if (isBool(body["sleepIcon"]) && body["sleepIcon"].as<bool>() != Icons::sleepIconEnabled()) {
    Icons::setSleepIconEnabled(body["sleepIcon"].as<bool>());
    redrawOut = true;
  }
  if (isBool(body["batteryIndicators"]) &&
      body["batteryIndicators"].as<bool>() != ScreenSettings::batteryIndicatorsEnabled()) {
    ScreenSettings::setBatteryIndicatorsEnabled(body["batteryIndicators"].as<bool>());
    redrawOut = true;
  }
  if (isBool(body["flipScreen"]) &&
      body["flipScreen"].as<bool>() != ScreenSettings::isScreenFlipped()) {
    ScreenSettings::setScreenRotation(body["flipScreen"].as<bool>());
    redrawOut = true;
  }
  if (isBool(body["darkMode"]) &&
      body["darkMode"].as<bool>() != ScreenSettings::darkModeEnabled()) {
    ScreenSettings::setDarkModeEnabled(body["darkMode"].as<bool>());
    redrawOut = true;
  }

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

  if (includeWifi && body["wifi"].is<JsonObjectConst>()) {
    applyWifiUpdate(body["wifi"].as<JsonObjectConst>());
  }

  if (isBool(body["lockIcon"]))
    Lock::setIconEnabled(body["lockIcon"].as<bool>());
  if (isBool(body["bookmarkToggle"]))
    BookmarkSettings::setToggleEnabled(body["bookmarkToggle"].as<bool>());
}

void handleGet() {
  JsonDocument doc;
  fillSettingsObject(doc.to<JsonObject>(), /*includeWifi=*/true);
  sendJson(200, doc);
}

void handlePost() {
  JsonDocument doc;
  if (!readJsonBody(doc))
    return;
  JsonObjectConst body = doc.as<JsonObjectConst>();
  String err;
  const char *code = nullptr;
  if (!validateSettingsObject(body, err, code)) {
    sendJsonError(400, err, code);
    return;
  }

  const bool readerActive = (g_currentScreen == &g_readerScreen) && g_bookview.book.isOpen();
  uint32_t savedByte = 0;
  if (readerActive && g_bookview.pages.contains(g_bookview.cursor.pageIndex))
    savedByte = g_bookview.pages.offsetAt(g_bookview.cursor.pageIndex);

  bool redraw = false;
  bool layoutChanged = false;
  applySettingsObject(body, /*includeWifi=*/true, redraw, layoutChanged);
  finalizeSettingsDisplayUpdate(redraw, layoutChanged, savedByte, readerActive);

  JsonDocument out;
  fillSettingsObject(out.to<JsonObject>(), /*includeWifi=*/true);
  sendJson(200, out);
}

} // namespace

void fillSettingsObject(JsonObject doc, bool includeWifi) {
  doc["ok"] = true;
  doc["language"] = Language::currentCode();
  doc["headerTitle"] = HeaderTitle::current();
  doc["headerTitleDefault"] = BuildInfo::kHeaderTitle;
  doc["flipScreen"] = ScreenSettings::isScreenFlipped();
  doc["darkMode"] = ScreenSettings::darkModeEnabled();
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

  JsonObject timings = doc["timings"].to<JsonObject>();
  const ClickTimings::TimingSettingSpec *specs = ClickTimings::timingSettings();
  for (uint8_t i = 0; i < ClickTimings::timingSettingsCount(); ++i) {
    JsonObject t = timings[kTimingKeys[i]].to<JsonObject>();
    t["value"] = specs[i].current();
    t["default"] = specs[i].defaultValue;
    t["min"] = specs[i].minValue();
    t["max"] = specs[i].maxValue();
  }

  if (includeWifi) {
    JsonObject wifi = doc["wifi"].to<JsonObject>();
    wifi["ssid"] = WifiCreds::ssid();
    // Stored passwords are never sent back to a browser.
    wifi["hasPassword"] = WifiCreds::pass().length() > 0;
    doc["wifiMaxNetworks"] = kMaxWifiNetworks;
    WifiProfile profiles[kMaxWifiNetworks];
    const int n = WifiCreds::loadAll(profiles);
    JsonArray nets = doc["wifiNetworks"].to<JsonArray>();
    for (int i = 0; i < n; ++i) {
      JsonObject net = nets.add<JsonObject>();
      net["ssid"] = profiles[i].ssid;
      net["hasPassword"] = profiles[i].pass.length() > 0;
    }
  }

  doc["statusbar"] = (int)Statusbar::mode();
  doc["lockIcon"] = Lock::iconEnabled();
  doc["bookmarkToggle"] = BookmarkSettings::toggleEnabled();
}

bool validateSettingsObject(JsonObjectConst body, String &errOut, const char *&codeOut) {
  if (!body["language"].isNull()) {
    const char *code = body["language"] | "";
    bool known = false;
    for (size_t i = 0; i < Language::count(); ++i)
      known = known || strcmp(code, Language::codeAt(i)) == 0;
    if (!known)
      return failVal(errOut, codeOut, D_LANGUAGE_INVALID, "language_invalid");
  }
  if (!body["statusbar"].isNull()) {
    const int mode = body["statusbar"] | -1;
    if (!body["statusbar"].is<int>() || mode < 0 || mode > 2)
      return failVal(errOut, codeOut, D_WEB_SETTINGS_INVALID, "statusbar_invalid");
  }
  if (!body["headerTitle"].isNull() && !body["headerTitle"].is<const char *>()) {
    return failVal(errOut, codeOut, D_WEB_SETTINGS_INVALID, "settings_invalid");
  }
  for (const char *key : {"fontSize", "lineGap", "sleepTimeout"}) {
    if (!body[key].isNull() && !body[key].is<int>())
      return failVal(errOut, codeOut, D_WEB_SETTINGS_INVALID, "settings_invalid");
  }
  for (const char *key : {"flipScreen", "darkMode", "sleepIcon", "batteryIndicators", "bionic",
                          "halfParagraphGaps", "noScreensaver", "lockOnSleep",
                          "lockIcon", "bookmarkToggle", "libraryMenuReset"}) {
    if (!body[key].isNull() && !isBool(body[key]))
      return failVal(errOut, codeOut, D_WEB_SETTINGS_INVALID, "settings_invalid");
  }
  if (!body["libraryMenu"].isNull() && !body["libraryMenu"].is<JsonArrayConst>()) {
    return failVal(errOut, codeOut, D_WEB_SETTINGS_INVALID, "settings_invalid");
  }
  JsonObjectConst buttons = body["buttons"];
  if (!body["buttons"].isNull()) {
    if (buttons.isNull())
      return failVal(errOut, codeOut, D_WEB_SETTINGS_INVALID, "settings_invalid");
    // Merged bindings must keep Next, Home and Menu reachable.
    bool hasNext = false, hasHome = false, hasMenu = false;
    for (const auto &g : kGestures) {
      const int action = buttons[g.key].isNull() ? (int)g.get() : (buttons[g.key] | -1);
      if (action < ACTION_NONE || action > ACTION_DARK_MODE)
        return failVal(errOut, codeOut, D_WEB_SETTINGS_INVALID, "settings_invalid");
      hasNext = hasNext || action == ACTION_NEXT;
      hasHome = hasHome || action == ACTION_HOME;
      hasMenu = hasMenu || action == ACTION_MENU;
    }
    if (!hasNext || !hasHome || !hasMenu)
      return failVal(errOut, codeOut, D_WEB_MISSING_REQUIRED_BUTTON_MSG, "buttons_invalid");
  }
  if (!body["timings"].isNull() && !body["timings"].is<JsonObjectConst>()) {
    return failVal(errOut, codeOut, D_WEB_SETTINGS_INVALID, "settings_invalid");
  }
  if (!body["wifi"].isNull()) {
    if (!body["wifi"].is<JsonObjectConst>())
      return failVal(errOut, codeOut, D_WEB_SETTINGS_INVALID, "settings_invalid");
    JsonObjectConst wifi = body["wifi"].as<JsonObjectConst>();
    if (!wifi["clear"].isNull() && !isBool(wifi["clear"]))
      return failVal(errOut, codeOut, D_WEB_SETTINGS_INVALID, "settings_invalid");
    if (!wifi["remove"].isNull() && !wifi["remove"].is<const char *>())
      return failVal(errOut, codeOut, D_WEB_SETTINGS_INVALID, "settings_invalid");
    if (!wifi["add"].isNull()) {
      if (!wifi["add"].is<JsonObjectConst>())
        return failVal(errOut, codeOut, D_WEB_SETTINGS_INVALID, "settings_invalid");
      JsonObjectConst add = wifi["add"].as<JsonObjectConst>();
      if (!add["ssid"].is<const char *>())
        return failVal(errOut, codeOut, D_WEB_SETTINGS_INVALID, "settings_invalid");
      String s = add["ssid"].as<const char *>();
      s.trim();
      if (s.length() == 0 || s.length() > 32)
        return failVal(errOut, codeOut, D_WEB_SETTINGS_INVALID, "settings_invalid");
      if (!add["password"].isNull() && !add["password"].is<const char *>())
        return failVal(errOut, codeOut, D_WEB_SETTINGS_INVALID, "settings_invalid");
    }
    if (!wifi["ssid"].isNull() && !wifi["ssid"].is<const char *>())
      return failVal(errOut, codeOut, D_WEB_SETTINGS_INVALID, "settings_invalid");
    if (!wifi["password"].isNull() && !wifi["password"].is<const char *>())
      return failVal(errOut, codeOut, D_WEB_SETTINGS_INVALID, "settings_invalid");
  }
  return true;
}

void applySettingsObject(JsonObjectConst body, bool includeWifi, bool &redrawOut,
                         bool &layoutChangedOut) {
  if (body["language"].is<const char *>() &&
      strcmp(body["language"].as<const char *>(), Language::currentCode()) != 0) {
    if (Language::setLanguage(body["language"].as<const char *>())) {
      redrawOut = true;
    }
  }
  if (body["statusbar"].is<int>() && body["statusbar"].as<int>() != (int)Statusbar::mode()) {
    Statusbar::setMode(Statusbar::Mode(body["statusbar"].as<int>()));
    redrawOut = true;
  }
  if (applyReading(body)) {
    layoutChangedOut = true;
  }
  applyRest(body, includeWifi, redrawOut);
}

void finalizeSettingsDisplayUpdate(bool redraw, bool layoutChanged, uint32_t savedByte,
                                   bool readerActive) {
  if (readerActive && layoutChanged) {
    g_bookview.pages.reset();
    int newPage = findPageForOffset(savedByte);
    if (newPage < 0)
      newPage = 0;
    g_bookview.cursor.pageIndex = newPage;
    g_bookview.cursor.pageTurnsSinceFull = 0;
    PreferencesStore kv(prefs);
    saveSavedPage(kv, g_bookview.book.key(), newPage);
    forceNextRenderFull();
    renderCurrentPage();
  } else if (redraw) {
    forceNextMenuFrameFull();
    if (g_currentScreen)
      g_currentScreen->draw();
  }
}

void registerSettingsApiRoutes() {
  server.on("/api/settings", HTTP_GET, handleGet);
  server.on("/api/settings", HTTP_POST, handlePost);
}
