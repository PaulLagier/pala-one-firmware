#include "src/ui/reader_index_feedback.h"
#include "src/ui/screens/bookmarks/bookmark_list_screen.h"

#include "src/hal/display.h"
#include "src/pure/hashing.h"
#include "src/storage/book_metadata.h"
#include "src/storage/library.h" // g_library
#include "src/ui/font.h"
#include "src/ui/lock.h"
#include "src/ui/reader.h"
#include "src/ui/reader_actions.h"
#include "src/ui/screen_settings.h"
#include "src/ui/screens/bookmarks/book_select_screen.h"
#include "src/ui/screens/bookmarks/preview_screen.h"
#include "src/ui/screens/bookmarks/session.h"
#include "src/ui/screens/library_screen.h"
#include "src/ui/sleep.h"
#include "src/ui/text.h"
#include "src/ui/widgets.h"

void BookmarkListScreen::onEnter() { draw(); }

void BookmarkListScreen::draw() {
  if (g_bookmarkSession.bookIndex < 0 || g_bookmarkSession.bookIndex >= g_library.bookCount) {
    nextScreen = &g_bmBookSelectScreen;
    return;
  }

  prepareMenuFrame();
  Font::useBody();
  int y = drawSectionHeader(D_BOOKMARKS_HEADER);

  String filePath = String(g_library.books[g_bookmarkSession.bookIndex].path);
  String key = prefKeyForBook(filePath);
  g_bookmarkSession.count =
      loadBookmarksForKey(key, g_bookmarkSession.pages, g_bookmarkSession.offsets);
  if (g_bookmarkSession.selectedIndex >= (int)g_bookmarkSession.count)
    g_bookmarkSession.selectedIndex = max(0, (int)g_bookmarkSession.count - 1);

  if (g_bookmarkSession.count == 0) {
    drawMenuRow(y, D_BOOKMARKS_NONE, false);
    display.update();
    return;
  }

  File f = FS.open(filePath, "r");
  if (!f) {
    drawMenuRow(y, D_BOOKMARKS_OPEN_FAILED, false);
    display.update();
    return;
  }

  drawScrollableList(y, (int)g_bookmarkSession.count, g_bookmarkSession.selectedIndex,
                     [&](int idx, int rowY, bool selected, int /*budget*/) {
                       int targetPage = (int)g_bookmarkSession.pages[idx];
                       uint32_t pageOff = resolveBookmarkOffset(filePath, (uint32_t)targetPage,
                                                                g_bookmarkSession.offsets[idx]);
                       String sn = bookmarkLabelAt(f, filePath, pageOff, targetPage);
                       drawMenuRow(rowY, sn, selected);
                       return 1;
                     });

  f.close();
  display.update();
}

void BookmarkListScreen::onButton(const ButtonEvent &e) {

  if (!e.any())
    return;

  if (g_bookmarkSession.selectedIndex >= (int)g_bookmarkSession.count)
    g_bookmarkSession.selectedIndex = max(0, (int)g_bookmarkSession.count - 1);

  switch (Gestures::actionFor(e.kind)) {
  case ACTION_NEXT:
    if (g_bookmarkSession.count > 0) {
      g_bookmarkSession.selectedIndex++;
      if (g_bookmarkSession.selectedIndex >= (int)g_bookmarkSession.count)
        g_bookmarkSession.selectedIndex = 0;
    }
    draw();
    return;
  case ACTION_PREV:
    if (g_bookmarkSession.count > 0) {
      g_bookmarkSession.selectedIndex--;
      if (g_bookmarkSession.selectedIndex < 0)
        g_bookmarkSession.selectedIndex = (int)g_bookmarkSession.count - 1;
    }
    draw();
    return;
  case ACTION_MENU:
    if (g_bookmarkSession.count == 0)
      return;

    if (openBookByIndex(g_bookmarkSession.bookIndex)) {
      // Navigate by the bookmark's stored byte offset (invariant under
      // font/layout changes). The stored page number is just a stale
      // label; the offset is the source of truth for "where the user was."
      //
      // Legacy fallback: bookmarks saved by earlier firmware may have had
      // their offset invalidated to `kOffsetUnset` on font change. For those,
      // fall back to the stored page number — wrong-but-stable behavior
      // matching the old code. They'll heal next time the user re-saves.
      uint32_t off = g_bookmarkSession.offsets[g_bookmarkSession.selectedIndex];
      if (off == kOffsetUnset) {
        int storedPage = (int)g_bookmarkSession.pages[g_bookmarkSession.selectedIndex];
        g_bookview.cursor.pageIndex = storedPage;
      } else {
        g_bookview.cursor.pageIndex = findPageForOffset(off);
      }
      nextScreen = &g_bmPreviewScreen;
    } else {
      nextScreen = &g_libraryScreen;
    }
    return;
  case ACTION_HOME:
    nextScreen = &g_bmBookSelectScreen;
    return;
  case ACTION_LOCK:
    Lock::engage();
    Sleep::enter();
    return;
  case ACTION_ROTATE:
    ScreenSettings::toggleScreenRotation();
    draw();
    return;
  case ACTION_DARK_MODE:
    ScreenSettings::toggleDarkMode();
    draw();
    return;
  default:
    return;
  }
}
