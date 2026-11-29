#include "src/ui/screens/bookmarks/preview_screen.h"

#include "src/config.h"
#include "src/ui/lock.h"
#include "src/ui/reader.h"
#include "src/ui/reader_actions.h"
#include "src/ui/screen_settings.h"
#include "src/ui/screens/bookmarks/bookmark_list_screen.h"
#include "src/ui/screens/reader_screen.h"
#include "src/ui/sleep.h"
#include "src/ui/text.h"

void BookmarkPreviewScreen::onEnter() {

  draw();
}

void BookmarkPreviewScreen::draw() {

  renderCurrentPage();
}

void BookmarkPreviewScreen::onButton(const ButtonEvent &e) {
  if (!e.any())
    return;

  switch (Gestures::actionFor(e.kind)) {
  case ACTION_HOME:
    // Cancel — full clear so we don't leave a half-open state for the next
    // screen. The bookmark list screen opens its own file handle for labels.
    cancel();
    return;
  case ACTION_MENU:
    // Commit — keep the book open, hand off to reader. Force-save progress
    // at the bookmark's page so a sleep-before-render still resumes here.
    persistReaderState();
    nextScreen = &g_readerScreen;
    return;
  case ACTION_PREV:
    if (retreatPage())
      renderCurrentPage();
    return;
  case ACTION_NEXT:
    if (advancePage())
      renderCurrentPage();
    return;
  case ACTION_LOCK:
    Lock::engage();
    Sleep::enter();
    return;
  case ACTION_ROTATE:
    ScreenSettings::toggleScreenRotation();
    g_bookview.cursor.pageTurnsSinceFull = FULL_REFRESH_EVERY_N_PAGES;
    renderCurrentPage();
    return;
  case ACTION_DARK_MODE:
    ScreenSettings::toggleDarkMode();
    renderCurrentPage();
    return;
  default:
    return;
  }
}

void BookmarkPreviewScreen::onSleep() {
  // Preview is transient — don't commit progress, don't arm wake state.
  // Wake state stays empty, so next boot lands in library; resetBookView()
  // drops the file handle plus the cursor/pages so we don't leave any
  // half-state for the (eventual) library entry to mop up.
  resetBookView();
}

void BookmarkPreviewScreen::cancel() {
  resetBookView();
  nextScreen = &g_bmListScreen;
}
