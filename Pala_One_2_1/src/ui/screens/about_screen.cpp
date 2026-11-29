#include "src/ui/screens/about_screen.h"

#include "src/hal/battery.h"
#include "src/hal/display.h"
#include "src/ui/font.h"
#include "src/ui/lock.h"
#include "src/ui/reader_actions.h"
#include "src/ui/screen_settings.h"
#include "src/ui/screens/library_screen.h"
#include "src/ui/sleep.h"
#include "src/ui/widgets.h"
#include "src/build_info.h"

void AboutScreen::onEnter() {
  draw();
}

static const char *actionLabel(ButtonAction action) {
  switch (action) {
    case ACTION_NEXT:
      return D_ACTION_NEXT_LABEL;
    case ACTION_PREV:
      return D_ACTION_PREV_LABEL;
    case ACTION_MENU:
      return D_ACTION_OPEN_LABEL;
    case ACTION_LOCK:
      return D_ACTION_LOCK_LABEL;
    case ACTION_HOME:
      return D_ACTION_HOME_LABEL;
    case ACTION_BOOKMARK:
      return D_ACTION_BOOKMARK_LABEL;
    case ACTION_ROTATE:
      return D_ACTION_ROTATE_LABEL;
    case ACTION_DARK_MODE:
      return D_ACTION_DARK_MODE_LABEL;
    case ACTION_NONE:
    default:
      return D_ACTION_NONE_LABEL;
  }
}

void AboutScreen::draw() {
  prepareMenuFrame();
  Font::useUiSmall();
  const int ascent = u8g2.getFontAscent();
  const int minStep = (ascent - u8g2.getFontDescent()) + 1;
  // No status tray here: the extended battery block drawn below is ~79px
  // wide and occupies the same right-hand band the tray would.
  int y = drawSectionHeader(D_ABOUT_HEADER, false, false);
  drawBatteryTopRight(true);

  struct AboutRow {
    const char *label;
    const char *value;
  };
  AboutRow rows[8];
  int rowCount = 0;
  rows[rowCount++] = {D_ABOUT_FIRMWARE_PREFIX, BuildInfo::kFirmwareVersion};
  rows[rowCount++] = {D_ABOUT_GESTURE_CLICK, actionLabel(Gestures::actionShort())};
  rows[rowCount++] = {D_ABOUT_GESTURE_CLICK_2, actionLabel(Gestures::actionDouble())};
  rows[rowCount++] = {D_ABOUT_GESTURE_CLICK_3, actionLabel(Gestures::actionTriple())};
  if (Gestures::actionQuad() != ACTION_NONE) {
    rows[rowCount++] = {D_ABOUT_GESTURE_CLICK_4, actionLabel(Gestures::actionQuad())};
  }
  rows[rowCount++] = {D_ABOUT_GESTURE_HOLD, actionLabel(Gestures::actionLong())};
  rows[rowCount++] = {D_ABOUT_GESTURE_LONG_HOLD, actionLabel(Gestures::actionExtraLong())};
  rows[rowCount++] = {D_ABOUT_GESTURE_CLICK_HOLD, actionLabel(Gestures::actionClickHold())};

  int lineH = minStep + 2;
  const int avail = SCREEN_H - 2 - y;
  if (rowCount > 1 && (rowCount - 1) * lineH > avail) {
    lineH = max(minStep, avail / (rowCount - 1));
  }

  // Left padding to align all the action labels
  int leftPad = MARGIN_X;
  for (int i = 0; i < rowCount; i++) {
    Font::useBold();
    int leftStrWidth = MARGIN_X;
    leftStrWidth += u8g2.getUTF8Width(rows[i].label);
    leftStrWidth += u8g2.getUTF8Width(D_ABOUT_GESTURE_SEPARATOR);
    if (leftStrWidth > leftPad) {
      leftPad = leftStrWidth;
    }
  }

  for (int i = 0; i < rowCount; i++) {
    int x = MARGIN_X;
    u8g2.setCursor(x, y);
    Font::useBold();
    u8g2.print(rows[i].label);
    x += u8g2.getUTF8Width(rows[i].label) + 1;
    u8g2.setCursor(x, y);
    u8g2.print(D_ABOUT_GESTURE_SEPARATOR);
    x += u8g2.getUTF8Width(D_ABOUT_GESTURE_SEPARATOR) + 1;
    Font::useBody();
    u8g2.setCursor((i == 0) ? x : leftPad, y);
    u8g2.print(rows[i].value);
    y += lineH;
  }

  display.update();
}

void AboutScreen::onButton(const ButtonEvent& e) {
  if (!e.any()) return;

  if (Gestures::isAction(e, ACTION_LOCK)) {
    Lock::engage();
    Sleep::enter();
    return;
  }
  if (Gestures::isAction(e, ACTION_ROTATE)) {
    ScreenSettings::toggleScreenRotation();
    draw();
    return;
  }
  if (Gestures::isAction(e, ACTION_DARK_MODE)) {
    ScreenSettings::toggleDarkMode();
    draw();
    return;
  }
  if (Gestures::isAction(e, ACTION_HOME)) {
    nextScreen = &g_libraryScreen;
  }
}
