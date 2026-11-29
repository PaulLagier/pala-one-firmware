#include "src/ui/reader_index_feedback.h"
#include "src/ui/screens/bookmarks/book_select_screen.h"

#include "src/hal/display.h"
#include "src/storage/library.h" // g_library
#include "src/ui/font.h"
#include "src/ui/lock.h"
#include "src/ui/reader_actions.h"
#include "src/ui/screen_settings.h"
#include "src/ui/screens/bookmarks/bookmark_list_screen.h"
#include "src/ui/screens/bookmarks/session.h"
#include "src/ui/screens/library_screen.h"
#include "src/ui/sleep.h"
#include "src/ui/widgets.h"

void BookmarkBookSelectScreen::onEnter() { draw(); }

void BookmarkBookSelectScreen::draw() {

  prepareMenuFrame();
  Font::useBody();
  int y = drawSectionHeader(D_BOOKMARKS_HEADER);

  if (g_library.bookCount == 0) {
    drawMenuRow(y, D_BOOKMARKS_NO_BOOKS, false);
    display.update();
    return;
  }

  drawScrollableList(y, g_library.bookCount, g_bookmarkSession.bookIndex,
                     [&](int idx, int rowY, bool selected, int /*budget*/) {
                       drawMenuRow(rowY, String(g_library.books[idx].name), selected);
                       return 1;
                     });

  display.update();
}

void BookmarkBookSelectScreen::onButton(const ButtonEvent &e) {
  if (!e.any())
    return;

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
    return;
  }

  if (g_library.bookCount == 0) {
    nextScreen = &g_libraryScreen;
    return;
  }

  switch (Gestures::actionFor(e.kind)) {
  case ACTION_NEXT:
    g_bookmarkSession.bookIndex++;
    if (g_bookmarkSession.bookIndex >= g_library.bookCount)
      g_bookmarkSession.bookIndex = 0;
    draw();
    return;
  case ACTION_PREV:
    g_bookmarkSession.bookIndex--;
    if (g_bookmarkSession.bookIndex < 0)
      g_bookmarkSession.bookIndex = g_library.bookCount - 1;
    draw();
    return;
  case ACTION_MENU:
    g_bookmarkSession.selectedIndex = 0;
    nextScreen = &g_bmListScreen;
    return;
  default:
    return;
  }
}
