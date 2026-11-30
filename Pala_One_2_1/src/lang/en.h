#ifndef PALA_LANG_EN_H
#define PALA_LANG_EN_H

// ============================================================================
//  English (en) string table — canonical key set.
//  See src/lang/lang.h for the authoring rule + selection mechanism.
// ============================================================================

// ----------------------------------------------------------------------------
//  Boot / fatal screens (Pala_One_2_1.ino)
// ----------------------------------------------------------------------------
#define D_BOOT_STORAGE_ERROR        "Storage error"
#define D_BOOT_TRY_FACTORY_RESET    "Try factory reset"

// ----------------------------------------------------------------------------
//  About screen (src/ui/screens/about_screen.cpp)
// ----------------------------------------------------------------------------
#define D_ABOUT_HEADER              "Device"
#define D_ABOUT_FIRMWARE_PREFIX     "Firmware"
#define D_ABOUT_GESTURE_CLICK       "click"
#define D_ABOUT_GESTURE_CLICK_2     "click x 2"
#define D_ABOUT_GESTURE_CLICK_3     "click x 3"
#define D_ABOUT_GESTURE_CLICK_HOLD  "click + hold"
#define D_ABOUT_GESTURE_HOLD        "hold"
#define D_ABOUT_GESTURE_LONG_HOLD   "long hold"
#define D_ABOUT_GESTURE_SEPARATOR   ": "

// ----------------------------------------------------------------------------
// Action names  (src/ui/reader_actions.cpp)
// ----------------------------------------------------------------------------
#define D_ACTION_NONE_LABEL     "None"
#define D_ACTION_NEXT_LABEL     "Next"
#define D_ACTION_OPEN_LABEL     "Open/Select"
#define D_ACTION_BOOKMARK_LABEL "Bookmark"
#define D_ACTION_HOME_LABEL     "Home"
#define D_ACTION_LOCK_LABEL     "Lock"
#define D_ACTION_MENU_LABEL     "Menu"
#define D_ACTION_ROTATE_LABEL   "Flip screen"

// ----------------------------------------------------------------------------
//  Library screen — section title + system menu entries
//  (src/ui/screens/library_screen.cpp). The "+ " / "- " expansion indicators
//  in entryLabel() are visual symbols and intentionally NOT translated.
// ----------------------------------------------------------------------------
#define D_MENU_BOOKMARKS            "Bookmarks"
#define D_MENU_LIST                 "List"
#define D_MENU_SETTINGS             "Layout Settings"
#define D_MENU_APPS                 "Apps"
#define D_MENU_STATISTICS           "Statistics"
#define D_MENU_DEVICE               "Device"
#define D_MENU_UPLOAD               "Upload"
#define D_LIBRARY_OPEN_FAILED       "Open failed"
#define D_LIBRARY_TRY_UPLOAD        "Try upload again"

// ----------------------------------------------------------------------------
//  Statistics screen (src/ui/screens/statistics_screen.cpp). The *_FMT
//  strings are snprintf templates with %u / %llu placeholders — keep the
//  positional order across translations.
// ----------------------------------------------------------------------------
#define D_STATS_HEADING                "Statistics"
#define D_STATS_STREAK_CURRENT_FMT     "Current streak: %u days"
#define D_STATS_STREAK_LONGEST_FMT     "Longest: %u  Sessions: %u"
#define D_STATS_LIFETIME_PAGES_FMT     "Pages turned: %llu"
#define D_STATS_LIFETIME_PRESSES_FMT   "Button presses: %llu"

// ----------------------------------------------------------------------------
//  List screen (src/ui/screens/list_screen.cpp)
// ----------------------------------------------------------------------------
#define D_LIST_HEADER               "List"
#define D_LIST_NONE                 "No items"

// ----------------------------------------------------------------------------
//  Settings screen (src/ui/screens/settings_screen.cpp). For the most part we
//  reuse the same labels as the Web UI, but a few we need to redefine due to
//  embedded html elements.
// ----------------------------------------------------------------------------
#define D_SETTINGS_HEADER           "Layout Settings"

#define D_SETTINGS_GAP_0            "0 - compact"
#define D_SETTINGS_GAP_1            "1 - normal"
#define D_SETTINGS_GAP_2            "2 - relaxed"
#define D_SETTINGS_GAP_3            "3 - loose"

#define D_SETTINGS_SIZE_8           "8 - tiny"
#define D_SETTINGS_SIZE_10          "10 - small"
#define D_SETTINGS_SIZE_12          "12 - medium"
#define D_SETTINGS_SIZE_14          "14 - large"

// ----------------------------------------------------------------------------
//  Upload screen (src/ui/screens/upload_screen.cpp)
// ----------------------------------------------------------------------------
#define D_UPLOAD_HEADER             "Upload"
#define D_UPLOAD_WIFI               "Wi-Fi"
#define D_UPLOAD_PASSWORD           "Password"
#define D_UPLOAD_OPEN               "Open"
#define D_UPLOAD_CONNECTING         "Connecting"
#define D_UPLOAD_CONNECTED          "Connected"
#define D_UPLOAD_HOTSPOT_HINT_L1    "Press button to"
#define D_UPLOAD_HOTSPOT_HINT_L2    "use hotspot instead"

// ----------------------------------------------------------------------------
//  Apps screen (src/ui/screens/apps_screen.cpp)
// ----------------------------------------------------------------------------
#define D_APPS_HEADER               "Apps"
#define D_APPS_NONE                 "No apps installed"

// ----------------------------------------------------------------------------
//  Update screen (src/ui/screens/update_screen.cpp)
// ----------------------------------------------------------------------------
#define D_MENU_UPDATE               "Firmware Update"
#define D_UPDATE_HEADER             "Firmware Update"
#define D_UPDATE_VERSION_PREFIX     "Current Version: "
#define D_UPDATE_CHANNEL_LABEL      "Select Firmware Channel:"
#define D_UPDATE_CHAN_STABLE        "Stable"
#define D_UPDATE_CHAN_DEV           "Dev"
#define D_UPDATE_BTN_CHECK          "[ Check for update ]"
#define D_UPDATE_NO_CREDS_L1        "No Wi-Fi credentials."
#define D_UPDATE_NO_CREDS_L2        "Setup via web installer."
#define D_UPDATE_CONNECTING         "Connecting..."
#define D_UPDATE_CONN_FAILED        "Wi-Fi connection failed"
#define D_UPDATE_CHECKING           "Checking..."
#define D_UPDATE_SERVER_FAIL        "Cannot reach update server"
#define D_UPDATE_UP_TO_DATE         "Already up to date"
#define D_UPDATE_AVAILABLE_PREFIX   "Available: "
#define D_UPDATE_BTN_INSTALL        "[ Install update ]"
#define D_UPDATE_INSTALLING         "Installing..."
#define D_UPDATE_DOWNLOAD_FAILED    "Download failed"
#define D_UPDATE_REBOOT_MSG         "Update installed"
#define D_UPDATE_REBOOT_HINT        "2x to reboot"

// ----------------------------------------------------------------------------
//  Bookmarks screens
//  (src/ui/screens/bookmarks/{book_select_screen,bookmark_list_screen}.cpp)
// ----------------------------------------------------------------------------
#define D_BOOKMARKS_HEADER          "Bookmarks"
#define D_BOOKMARKS_NO_BOOKS        "No books"
#define D_BOOKMARKS_NONE            "No bookmarks"
#define D_BOOKMARKS_OPEN_FAILED     "Open failed"

// ----------------------------------------------------------------------------
//  Reader (src/ui/reader.cpp)
// ----------------------------------------------------------------------------
#define D_READER_BOOK_EMPTY         "Book empty"
#define D_READER_BACK_LIBRARY       "Back to library"
#define D_READER_INDEXING_TITLE     "Preparing book..."
#define D_READER_INDEXING_DETAIL    "Rebuilding page index"

// ----------------------------------------------------------------------------
//  Reader menu overlay (src/ui/reader_menu.cpp). Both *_FMT strings are
//  snprintf templates rendered into a char[64]; keep the argument order —
//  PAGE_OF_FMT takes (page, total, percent), PAGE_PCT_FMT takes (page,
//  percent). STATUSBAR_FMT's %s is one of the D_STATUSBAR_MODE_* labels.
// ----------------------------------------------------------------------------
#define D_READER_MENU_HEADING       "Reading"
#define D_READER_MENU_PAGE_OF_FMT   "Page %d of %d  (%d%%)"
#define D_READER_MENU_PAGE_PCT_FMT  "Page %d  (%d%% of book)"
#define D_READER_MENU_STATUSBAR_FMT "Statusbar: %s"
#define D_READER_MENU_HINT          "click: cycle  2x: close"
#define D_STATUSBAR_MODE_FULL       "Full"
#define D_STATUSBAR_MODE_MINIMAL    "Minimal"
#define D_STATUSBAR_MODE_HIDDEN     "Hidden"

// ----------------------------------------------------------------------------
//  Toasts (src/ui/screen_settings.cpp, src/storage/statistics.cpp)
// ----------------------------------------------------------------------------
#define D_TOAST_SCREEN_FLIPPED      "Flipped"
#define D_TOAST_STREAK_DAY_FMT      "Reading streak: day %u"


// ----------------------------------------------------------------------------
//  App loader error overlay (src/ui/pala_api_impl.cpp paintLoadError)
// ----------------------------------------------------------------------------
#define D_APP_ERR_TITLE             "App error"
#define D_APP_ERR_NULL_PATH         "null path"
#define D_APP_ERR_NOT_FOUND         "App not found"
#define D_APP_ERR_TOO_SMALL         "App too small"
#define D_APP_ERR_INVALID_FILE      "Invalid file"
#define D_APP_ERR_TOO_LARGE         "App too large"
#define D_APP_ERR_SIZE_LIMIT        "> 48 KB"
#define D_APP_ERR_READ              "Read error"
#define D_APP_ERR_PARTIAL_READ      "Partial read"
#define D_APP_ERR_NO_EXEC_MEM       "No exec memory"
#define D_APP_ERR_BAD_FILE          "Bad app file"
#define D_APP_ERR_WRONG_MAGIC       "Wrong magic"
#define D_APP_ERR_API_MISMATCH      "API mismatch"
#define D_APP_ERR_API_FMT           "API v%u, need v%u"
#define D_APP_ERR_BAD_ENTRY         "Bad entry offset"
#define D_APP_ERR_BAD_RELOC         "Bad reloc table"
#define D_APP_ERR_RELOC_RANGE       "Reloc out of range"

// ----------------------------------------------------------------------------
//  Bookmark add toasts (src/pure/bookmarks_codec.cpp)
//  These are pointers returned from a pure module and rendered via Toast::show
//  in reader_screen.cpp.
// ----------------------------------------------------------------------------
#define D_TOAST_BOOKMARK_EXISTS     "Bookmark exists"
#define D_TOAST_BOOKMARK_SAVED      "Bookmark saved"

// ----------------------------------------------------------------------------
//  Lock / screensaver (src/ui/sleep.cpp, Pala_One_2_1.ino)
// ----------------------------------------------------------------------------
#define D_SCREENSAVER_LOCKED        "Locked"
#define D_TOAST_UNLOCKED            "Unlocked"

// ============================================================================
//  Web UI (captive portal) — strings embedded in HTML via adjacent-literal
//  concatenation. All endpoints declare Content-Type: charset=utf-8 already,
//  so accented characters survive transit unchanged.
// ============================================================================

// ----------------------------------------------------------------------------
//  Shared chrome / storage card (src/web/chrome.{h,cpp})
// ----------------------------------------------------------------------------
#define D_WEB_STORAGE_HEADING       "Storage"
#define D_WEB_STORAGE_BOOKS         "Books"
#define D_WEB_STORAGE_USED          "Used"
#define D_WEB_STORAGE_FREE          "Free"
#define D_WEB_STORAGE_TOTAL         "Total"
#define D_WEB_STORAGE_PCT_SUFFIX    "% of internal storage currently used."

// ----------------------------------------------------------------------------
//  Navigation links (used across multiple route handlers)
// ----------------------------------------------------------------------------
#define D_WEB_NAV_HOME              "Home"
#define D_WEB_NAV_FILES             "Files"
#define D_WEB_NAV_BOOKMARKS         "Bookmarks"
#define D_WEB_NAV_LIST              "List"
#define D_WEB_NAV_SCREENSAVER       "Screensaver"
#define D_WEB_NAV_SETTINGS          "Settings"
#define D_WEB_NAV_FACTORY_RESET     "Factory reset"
#define D_WEB_NAV_BACK              "Back"

// ----------------------------------------------------------------------------
//  Theme toggle in the page header (src/web/chrome.cpp webPageStart). The
//  title is emitted inside a single-quoted HTML attribute, so it follows the
//  no-apostrophe rule from lang.h.
// ----------------------------------------------------------------------------
#define D_WEB_THEME_TOGGLE_TITLE    "Light or dark appearance"
#define D_WEB_THEME_DARK_MODE       "Dark mode"
#define D_WEB_THEME_LIGHT_MODE      "Light mode"

// ----------------------------------------------------------------------------
//  Home page (src/web/files.cpp handleRoot)
// ----------------------------------------------------------------------------
#define D_WEB_HOME_TITLE            "Pala One"
#define D_WEB_HOME_FW_PREFIX        "Firmware "
#define D_WEB_HOME_MIDDOT_SEP       " &middot; "
#define D_WEB_HOME_BOOKS_SUFFIX     " books"
#define D_WEB_HOME_FREE_LABEL       "Free: "
#define D_WEB_HOME_STORAGE_WARN     "&#9888; Storage is not available or almost full. If uploads fail, delete books or use Factory reset from this web UI."
#define D_WEB_UPLOAD_BOOK_HEADING   "Upload book"
#define D_WEB_UPLOAD_BOOK_DESC      "Send UTF-8 .txt or .md files to <b>/books</b> on the device, then sort them into folders from the Files page."
#define D_WEB_UPLOAD_BOOK_BUTTON    "Upload"
#define D_WEB_MANAGE_FILES_BUTTON   "Manage files"
#define D_WEB_INSTALL_APP_HEADING   "Install app"
#define D_WEB_INSTALL_APP_DESC      "Upload a Pala app binary (<b>.bin</b>) to <b>/apps</b>. The header is validated before commit; only files with the correct magic and API version are accepted. Open <b>Apps</b> from the library to launch."
#define D_WEB_INSTALL_APP_BUTTON    "Install app"
#define D_WEB_NOTES_HEADING         "Notes"
#define D_WEB_NOTES_DESC            "Uploaded books are normalized and compacted before saving, so a source file can be larger than the final stored file. Markdown (.md) markup is rendered in Helvetica with bionic reading off. The reader is optimized for UTF-8 text and Latin-based languages."

// ----------------------------------------------------------------------------
//  Files page (src/web/files.cpp handleFiles + folder/move/jump forms)
// ----------------------------------------------------------------------------
#define D_WEB_FILES_HEADING         "Files"
#define D_WEB_FILES_SUBTITLE        "Manage books, folders and library structure for Pala One."
#define D_WEB_CREATE_FOLDER_HEADING "Create folder"
#define D_WEB_CREATE_FOLDER_PLACEHOLDER "books or classics/english"
#define D_WEB_CREATE_FOLDER_BUTTON  "Create folder"
#define D_WEB_CREATE_FOLDER_HINT    "Folders live inside /books."
#define D_WEB_FOLDERS_HEADING       "Folders"
#define D_WEB_NO_FOLDERS            "No folders yet. Books currently live in the root of /books."
#define D_WEB_CONFIRM_DELETE_FOLDER "Delete folder? Only empty folders can be deleted."
#define D_WEB_DELETE_BUTTON         "Delete"
#define D_WEB_LIBRARY_FILES_HEADING "Library files"
#define D_WEB_LIBRARY_FULL_WARN     "&#9888; Library full (80 books max). Delete books to make room."
#define D_WEB_FOLDER_LIMIT_WARN     "&#9888; Folder limit reached (32 max)."
#define D_WEB_NO_BOOKS_UPLOADED     "No books uploaded yet."
#define D_WEB_BOOK_ROOT             "Root"
#define D_WEB_BOOK_BYTES_LABEL      " bytes"
#define D_WEB_BOOK_FOLDER_LABEL     " &middot; folder: "
#define D_WEB_BOOK_FORMAT_MD        " &middot; Markdown"
#define D_WEB_BOOK_FORMAT_TXT       " &middot; plain text"
#define D_WEB_BOOK_CURRENT_PAGE     " &middot; current page: "
#define D_WEB_JUMP_BUTTON           "Jump"
#define D_WEB_JUMP_HINT             "Set the page that should open next on the device."
#define D_WEB_JUMP_HINT2            "The first open may take a moment."
#define D_WEB_PAGE_PLACEHOLDER      "Page"
#define D_WEB_MOVE_BUTTON           "Move"
#define D_WEB_MOVE_HINT             "Use the exact folder path."
#define D_WEB_MOVE_PLACEHOLDER      "leave blank for root"
#define D_WEB_CONFIRM_DELETE_FILE   "Delete file?"
#define D_WEB_DOWNLOAD_BUTTON       "Download"
#define D_WEB_TREAT_AS_MD_BUTTON    "Treat as Markdown"
#define D_WEB_TREAT_AS_TXT_BUTTON   "Treat as plain text"
#define D_WEB_APPS_PAGE_HEADING     "Apps"
#define D_WEB_NO_APPS_INSTALLED     "No apps installed."
#define D_WEB_CONFIRM_DELETE_APP    "Delete app?"

// ----------------------------------------------------------------------------
//  Plain-text 4xx/5xx error bodies (src/web/files.cpp, bookmarks.cpp,
//  apps_upload.cpp, find.cpp, screensavers.cpp). These reach the browser on
//  misformed requests; they surface as page content if the user navigates a
//  bad URL. The lowercase ones are argument-validation failures, the
//  capitalized ones are operation failures — keep that split in translation.
//  FILE_NAME_TOO_LONG's %d is MAX_FILE_NAME; %s is file name.
// ----------------------------------------------------------------------------
#define D_WEB_ERR_MISSING_ID            "missing id"
#define D_WEB_ERR_BAD_ID                "bad id"
#define D_WEB_ERR_MISSING_FOLDER        "missing folder"
#define D_WEB_ERR_BAD_FOLDER            "bad folder"
#define D_WEB_ERR_FOLDER_LIMIT          "folder limit reached"
#define D_WEB_ERR_MKDIR_FAILED          "mkdir failed"
#define D_WEB_ERR_FOLDER_NOT_FOUND      "folder not found"
#define D_WEB_ERR_FOLDER_NOT_EMPTY      "folder not empty"
#define D_WEB_ERR_DELETE_FAILED         "delete failed"
#define D_WEB_ERR_FOLDER_CREATE_FAILED  "folder create failed"
#define D_WEB_ERR_DEST_EXISTS           "destination exists"
#define D_WEB_ERR_MOVE_FAILED           "move failed"
#define D_WEB_ERR_FILE_NAME_TOO_LONG    "move failed: new path exceeds %d characters: %s"
#define D_WEB_ERR_MISSING_ID_PAGE       "missing id/page"
#define D_WEB_ERR_MISSING_ID_FORMAT     "missing id/format"
#define D_WEB_ERR_BAD_FORMAT            "bad format"
#define D_WEB_ERR_FORMAT_FAILED         "format change failed"
#define D_WEB_ERR_MISSING_BOOK_IDX      "missing book/idx"
#define D_WEB_ERR_BAD_BOOK              "bad book"
#define D_WEB_ERR_BAD_IDX               "bad idx"
#define D_WEB_ERR_MISSING_BOOK          "missing book"
#define D_WEB_ERR_MISSING_NAME          "missing name"
#define D_WEB_ERR_INVALID_NAME          "invalid name"
#define D_WEB_ERR_MISSING_OFFSET        "missing offset"
#define D_WEB_ERR_OPEN_FAILED           "Open failed"
#define D_WEB_ERR_NOT_FOUND             "Not found"
#define D_WEB_ERR_APP_NOT_FOUND         "App not found"

// ----------------------------------------------------------------------------
//  List page (src/web/list.cpp)
// ----------------------------------------------------------------------------
#define D_WEB_LIST_HEADING          "List"
#define D_WEB_LIST_SUBTITLE         "Create a simple shopping or to-do list for Pala One."
#define D_WEB_LIST_EDIT_HEADING     "Edit list"
#define D_WEB_LIST_EDIT_DESC        "Items appear on the device only when at least one line contains text. Hold the button on the device to mark an item as done."
#define D_WEB_LIST_ITEM_PLACEHOLDER "List item"
#define D_WEB_LIST_SAVE_BUTTON      "Save list"
#define D_WEB_LIST_DELETE_DONE      "Delete checked items"
#define D_WEB_LIST_HINT             "Blank rows are ignored. Checked rows can be removed directly."

// ----------------------------------------------------------------------------
//  Reset page (src/web/reset.cpp)
// ----------------------------------------------------------------------------
#define D_WEB_RESET_HEADING         "Factory Reset"
#define D_WEB_RESET_SUBTITLE        "Erase all books, bookmarks, progress, and custom assets."
#define D_WEB_RESET_CONFIRM_HEADING "Confirm reset"
#define D_WEB_RESET_WARNING         "This will delete ALL books, bookmarks and reading progress."
#define D_WEB_RESET_DETAIL          "The device filesystem will be formatted and settings will return to defaults."
#define D_WEB_RESET_YES_BUTTON      "Yes, reset"
#define D_WEB_RESET_COMPLETE_HEADING "Factory reset complete"
#define D_WEB_RESET_COMPLETE_DESC   "All books, bookmarks, progress and custom assets were removed. The device is now back to a clean state."
#define D_WEB_GO_HOME_BUTTON        "Go to home"
#define D_WEB_OPEN_FILES_BUTTON     "Open files"
#define D_WEB_RESET_SUCCESS_TITLE   "Reset complete"
#define D_WEB_RESET_SUCCESS_SUBTITLE "Pala One was reset successfully."
#define D_WEB_RESET_BANNER          "&#10003; Factory reset complete."

// ----------------------------------------------------------------------------
//  Settings page (src/web/settings.cpp)
// ----------------------------------------------------------------------------
#define D_WEB_SETTINGS_TITLE        "Pala One Settings"
#define D_WEB_SETTINGS_SUBTITLE_PREFIX "Firmware "
#define D_WEB_SETTINGS_SUBTITLE_SUFFIX " configuration page stored directly on the device."
#define D_WEB_SETTINGS_BACK_NAV     "&#8592; Home"
#define D_WEB_READING_HEADING       "Reading"
#define D_WEB_FONT_SIZE_LABEL       "Font size"
#define D_WEB_FONT_SIZE_8           "8px &mdash; tiny"
#define D_WEB_FONT_SIZE_10          "10px &mdash; small"
#define D_WEB_FONT_SIZE_12          "12px &mdash; medium"
#define D_WEB_FONT_SIZE_14          "14px &mdash; large"
#define D_WEB_FONT_SIZE_HINT        "Controls how many lines fit on each page."
#define D_WEB_SLEEP_AFTER_LABEL     "Sleep after"
#define D_WEB_SLEEP_30S             "30 seconds"
#define D_WEB_SLEEP_1M              "1 minute"
#define D_WEB_SLEEP_2M              "2 minutes"
#define D_WEB_SLEEP_5M              "5 minutes"
#define D_WEB_SLEEP_10M             "10 minutes"
#define D_WEB_SLEEP_30M             "30 minutes"
#define D_WEB_SLEEP_HINT            "Auto-sleep keeps battery draw low while idle."
#define D_WEB_LINE_SPACING_LABEL    "Line spacing"
#define D_WEB_LINE_SPACING_0        "0 px &mdash; compact"
#define D_WEB_LINE_SPACING_1        "1 px &mdash; normal"
#define D_WEB_LINE_SPACING_2        "2 px &mdash; relaxed"
#define D_WEB_LINE_SPACING_3        "3 px &mdash; loose"
#define D_WEB_LINE_SPACING_HINT     "A small change here can make text much easier to scan."
#define D_WEB_NO_SCREENSAVER_LABEL  "No-screensaver mode"
#define D_WEB_NO_SCREENSAVER_HINT   "Device still sleeps on the normal timer and refreshes the screen before going to sleep. Then it shows the last page of the book, and skips a full refresh on wake, so you can continue reading with a single click of the button without the interruption of a display refresh."
#define D_WEB_LOCK_ON_SLEEP_LABEL   "Lock on sleep"
#define D_WEB_LOCK_ON_SLEEP_HINT    "Automatically lock the device every time it goes to sleep. You will need to perform a long press to unlock on the next wake."
#define D_WEB_SAVE_SETTINGS_BUTTON  "Save settings"
#define D_WEB_LIBRARY_ORDER_HEADING  "Library menu"
#define D_WEB_LIBRARY_ORDER_INTRO    "Choose which items appear in the library and drag their order into the sequence you want. Hidden items do not appear at all."
#define D_WEB_LIBRARY_ORDER_REQUIRED  D_MENU_UPLOAD " is required and will always stay in the library."
#define D_WEB_LIBRARY_ORDER_SLOT_LABEL "Position"
#define D_WEB_LIBRARY_ORDER_HIDDEN   "Hidden"
#define D_WEB_LIBRARY_ORDER_RESET    "Restore default order"
#define D_WEB_LIBRARY_ORDER_HINT     "The screen uses this order immediately and keeps it after reboot."
#define D_WEB_SETTINGS_NO_EXTRAS    "No extra files, scripts, or fonts."
#define D_WEB_SCREENSAVER_HEADING   "Screensaver"
#define D_WEB_SCREENSAVER_SPECS     "Upload raw XBM bytes: <b>3904 bytes</b>, 250&times;122 px, 1-bit, LSB-first, 32 bytes per row."
#define D_WEB_SCREENSAVER_TIP       "Tip: use <a class='link' href='https://javl.github.io/image2cpp/' target='_blank'>image2cpp</a> with <b>Plain bytes</b>. Invert colors if needed."
#define D_WEB_SCREENSAVER_ACTIVE    "&#10003; Custom screensaver active."
#define D_WEB_CONFIRM_DEL_SCREENSAVER "Delete custom screensaver?"
#define D_WEB_SCREENSAVER_DEFAULT   "Using built-in screensaver."
#define D_WEB_SLEEP_IMAGE_LABEL     "Sleep image file"
#define D_WEB_SCREENSAVER_UPLOAD_BUTTON "Upload image"
#define D_WEB_MISSING_REQUIRED_BUTTON_MSG "The following actions must always be present: " D_WEB_BUTTONS_ACTION_HOME ", " D_WEB_BUTTONS_ACTION_NEXT ", " D_WEB_BUTTONS_ACTION_MENU

// Buttons / remappable hold-gestures section.
#define D_WEB_BUTTONS_HEADING       "Buttons"
#define D_WEB_BUTTONS_HINT          "You can remap click patterns to different actions"
#define D_WEB_BUTTONS_LONG          "Long press"
#define D_WEB_BUTTONS_SHORT         "Single click"
#define D_WEB_BUTTONS_DOUBLE        "Double click"
#define D_WEB_BUTTONS_TRIPLE        "Triple click"
#define D_WEB_BUTTONS_EXTRA_LONG    "Extra-long press"
#define D_WEB_BUTTONS_CLICK_HOLD    "Click, then hold"
#define D_WEB_BUTTONS_SAVE          "Save buttons"
#define D_WEB_BUTTONS_LOCK_HINT "Custom controls: repeat a gesture assigned to Lock to unlock. With legacy controls or no Lock binding, hold to unlock."
#define D_WEB_BUTTONS_ACTION_NONE     "None"
#define D_WEB_BUTTONS_ACTION_BOOKMARK "Bookmark page"
#define D_WEB_BUTTONS_ACTION_LOCK     "Lock device"
#define D_WEB_BUTTONS_ACTION_MENU     "OK/Open menu(Context dependent)"
#define D_WEB_BUTTONS_ACTION_ROTATE   "Flip screen orientation"
#define D_WEB_BUTTONS_ACTION_NEXT "Next item/page"
#define D_WEB_BUTTONS_ACTION_PREV "Previous item/page"
#define D_WEB_BUTTONS_ACTION_HOME "Go to main menu"
#define D_WEB_BUTTONS_LEGACY_HINT "Legacy controls ignore single, double, triple and quadruple click bindings."

// Click timing section.
#define D_WEB_TIMINGS_HEADING        "Click timing"
#define D_WEB_TIMINGS_INTRO          "Tune the behavior for clicks and hold gestures."
#define D_WEB_TIMINGS_GAP_LABEL      "Click gap"
#define D_WEB_TIMINGS_GAP_HINT       "How long a pause between releases may last before the current click burst is committed."
#define D_WEB_TIMINGS_SEQUENCE_LABEL "Click sequence"
#define D_WEB_TIMINGS_SEQUENCE_HINT  "Maximum total time allowed for a multi-click burst, measured from the first release."
#define D_WEB_TIMINGS_LONG_LABEL     D_WEB_BUTTONS_LONG " threshold"
#define D_WEB_TIMINGS_LONG_HINT      "Press duration that turns a hold into a " D_WEB_BUTTONS_LONG " instead of another " D_WEB_BUTTONS_SHORT "."
#define D_WEB_TIMINGS_VLONG_LABEL    D_WEB_BUTTONS_EXTRA_LONG " threshold"
#define D_WEB_TIMINGS_VLONG_HINT     "Press duration that upgrades a solo hold from " D_WEB_BUTTONS_LONG " to " D_WEB_BUTTONS_EXTRA_LONG "."
#define D_WEB_TIMINGS_DEBOUNCE_LABEL "Debounce"
#define D_WEB_TIMINGS_DEBOUNCE_HINT  "Events closer together than this are treated as switch bounce and ignored."
#define D_WEB_TIMINGS_RESET          "Reset"
#define D_WEB_TIMINGS_SAVE           "Save timings"
#define D_WEB_TIMINGS_DEFAULT_PREFIX "Default: "
// Device personalization card (src/web/settings.cpp).
#define D_WEB_DEVICE_HEADING        "Device"
#define D_WEB_DEVICE_INTRO          "Personalize the device name shown on the library screen header."
#define D_WEB_HEADER_TITLE_LABEL    "Header title"
#define D_WEB_HEADER_TITLE_HINT     "Shown at the top of the library screen. Leave empty for no title."
#define D_WEB_HEADER_TITLE_RESET    "Reset to default"
#define D_WEB_FLIP_SCREEN           "Flip screen orientation"
#define D_WEB_BATTERY_INDICATORS_LABEL "Hide battery indicators"
#define D_WEB_BATTERY_INDICATORS_HINT "When checked, battery status is visible on the " D_ABOUT_HEADER " screen only."

// Header status icons card (src/web/settings.cpp) — see src/ui/icons.h.
#define D_WEB_ICONS_HEADING         "Status icons"
#define D_WEB_ICONS_INTRO           "Small indicators shown in the menu header for states that use extra battery."
#define D_WEB_ICON_SLEEP_LABEL      "Show sleep-blocked icon"
#define D_WEB_ICON_SLEEP_HINT       "A crossed-out moon, shown while something is keeping the device awake - a connected computer, or an upload in progress."

// Wi-Fi card (src/web/settings.cpp) — the saved network the upload screen
// joins.
#define D_WEB_WIFI_HEADING            "Wi-Fi"
#define D_WEB_WIFI_INTRO              "The network the device joins for file upload. For security reasons, saved passwords will never be shown."
#define D_WEB_WIFI_SSID_LABEL         "SSID"
#define D_WEB_WIFI_PASSWORD_LABEL     "Password"
#define D_WEB_WIFI_SSID_PLACEHOLDER   "Network name"
#define D_WEB_WIFI_PASSWORD_PLACEHOLDER "Password"
#define D_WEB_WIFI_PASSWORD_SAVED_PLACEHOLDER "<saved>"
#define D_WEB_WIFI_SHOW_PASSWORD      "Show password"
#define D_WEB_WIFI_SAVE_BUTTON        "Save network"
#define D_WEB_WIFI_HINT               "Stored on device. Leave the SSID blank to forget it."

// ----------------------------------------------------------------------------
//  Upload (book + sleep image) routes (src/web/upload.cpp)
// ----------------------------------------------------------------------------
#define D_WEB_UPLOAD_COMPLETE_HEADING "Upload complete"
#define D_WEB_UPLOAD_COMPLETE_DESC  "Your book is now stored on the device and available in the library."
#define D_WEB_UPLOAD_BOOK_LABEL     "Book"
#define D_WEB_UPLOAD_STORED_SIZE    "Stored size"
#define D_WEB_UPLOAD_BOOKS_NOW      "Books now"
#define D_WEB_UPLOAD_FREE_SPACE     "Free space"
#define D_WEB_UPLOAD_ANOTHER        "Upload another"
#define D_WEB_UPLOAD_BOOK_SAVED     "Book saved successfully."
#define D_WEB_UPLOAD_FINISHED       "&#10003; Upload finished."
#define D_WEB_UPLOAD_ERR_FALLBACK   "Upload failed"
#define D_WEB_ERR_LIBRARY_FULL      "Library full"
#define D_WEB_ERR_NOT_ENOUGH_SPACE  "Not enough free space"
#define D_WEB_ERR_CANT_CREATE_TEMP_BOOK "Cannot create temp upload file"
#define D_WEB_ERR_WRITE_FAILED      "Write failed (out of space?)"
#define D_WEB_ERR_FINALIZE_UPLOAD   "Failed to finalize upload"
#define D_WEB_ERR_EMPTY_UPLOAD      "Empty upload"
#define D_WEB_ERR_UPLOAD_ABORTED    "Upload aborted"
#define D_WEB_SLEEP_UPLOAD_ERR_FALLBACK "Sleep image upload failed"
#define D_WEB_SLEEP_UPLOAD_HEADING  "Screensaver updated"
#define D_WEB_SLEEP_UPLOAD_DESC     "Your custom sleep image was saved successfully and will be shown the next time the device goes to sleep."
#define D_WEB_BACK_TO_SETTINGS      "Back to settings"
#define D_WEB_SLEEP_UPLOAD_SUBTITLE "Screensaver saved successfully."
#define D_WEB_SLEEP_UPLOAD_BANNER   "&#10003; Custom sleep image uploaded."
#define D_WEB_SLEEP_ERR_TEMP        "Cannot create temp sleep file"
#define D_WEB_SLEEP_ERR_SIZE        "Sleep image must be exactly 3904 bytes"
#define D_WEB_SLEEP_ERR_SAVE        "Failed to save sleep image"
#define D_WEB_SLEEP_ERR_ABORTED     "Sleep image upload aborted"

// ----------------------------------------------------------------------------
//  App upload route (src/web/apps_upload.cpp)
// ----------------------------------------------------------------------------
#define D_WEB_APP_UPLOAD_ERR_FALLBACK "App upload failed"
#define D_WEB_APP_INSTALLED_HEADING "App installed"
#define D_WEB_APP_INSTALLED_DESC    "Open the device, scroll the library to <b>Apps</b>, and double-click to launch."
#define D_WEB_APP_LABEL             "App"
#define D_WEB_APPS_NOW              "Apps now"
#define D_WEB_APP_INSTALLED_SUBTITLE "App saved to /apps/."
#define D_WEB_APP_INSTALLED_BANNER  "&#10003; App ready to run."
#define D_WEB_APP_VALID_OK          "OK"
#define D_WEB_APP_VALID_TOO_SMALL   "Invalid app (file too small)"
#define D_WEB_APP_VALID_BAD_MAGIC   "Invalid app (bad magic)"
#define D_WEB_APP_VALID_BAD_ENTRY   "Invalid app (bad entry offset)"
#define D_WEB_APP_VALID_BAD_RELOC   "Invalid app (bad reloc table)"
#define D_WEB_APP_VALID_API_FMT     "Invalid app (API v%u, need v%u)"
#define D_WEB_APP_VALID_INVALID     "Invalid app"
#define D_WEB_APPS_DIR_FULL         "Apps directory full"
#define D_WEB_ERR_CANT_CREATE_TEMP_APP "Cannot create temp app file"
#define D_WEB_APP_TOO_LARGE         "App too large (> 48 KB)"
#define D_WEB_APP_BINARY_TOO_SMALL  "App binary too small"
#define D_WEB_APP_CANT_READ_HEADER  "Could not read app header"
#define D_WEB_APP_FINALIZE_FAILED   "Failed to finalize app upload"
#define D_WEB_APP_UPLOAD_ABORTED    "App upload aborted"

// ----------------------------------------------------------------------------
//  Bookmarks web page (src/web/bookmarks.cpp)
// ----------------------------------------------------------------------------
#define D_WEB_BOOKMARKS_HEADING     "Bookmarks"
#define D_WEB_BOOKMARKS_SUBTITLE    "Saved reading positions for Pala One, grouped by book."
#define D_WEB_NO_BOOKS_YET          "No books available yet."
#define D_WEB_NO_BOOKMARKS_CARD     "No bookmarks"
#define D_WEB_BOOKMARKS_OPEN_FAILED_CARD "Open failed"
#define D_WEB_BOOKMARK_PILL_PREFIX  "Bookmark "
#define D_WEB_BOOKMARK_VIEW         "View"
#define D_WEB_CONFIRM_DELETE_BOOKMARK "Delete bookmark?"
#define D_WEB_BOOKMARK_DOWNLOAD_ALL "Download all bookmarks"
#define D_WEB_BOOKMARK_VIEW_HEADING "Bookmark View"
#define D_WEB_BOOKMARK_VIEW_SUBTITLE "Preview the saved page text for this bookmark."
#define D_WEB_BOOKMARK_VIEW_BACK_NAV "&#8592; Back"
#define D_WEB_BOOKMARK_PAGE_EMPTY   "(empty)"
#define D_WEB_BOOKMARK_OPEN_FAILED_DOT "Open failed."

// Bookmark export plaintext labels (the .txt file downloads).
// Separators (==== / ----) stay verbatim and are NOT translated.
#define D_WEB_BMEXPORT_BOOK         "Book: "
#define D_WEB_BMEXPORT_BOOKMARKS    "Bookmarks: "
#define D_WEB_BMEXPORT_BOOKMARK_LBL "Bookmark "
#define D_WEB_NO_BOOKMARKS_THIS_BOOK "No bookmarks for this book"

// ----------------------------------------------------------------------------
//  In-browser reader + find/jump (src/web/find.cpp).
// ----------------------------------------------------------------------------
#define D_WEB_READ_TITLE            "Read"
#define D_WEB_READ_SUBTITLE         "Browse and search the book in your browser. Use Jump to set the device's resume point."
#define D_WEB_READ_BYTES_LABEL      "bytes"
#define D_WEB_READ_CURRENT_PAGE_LABEL "current page:"
#define D_WEB_READ_FIND_PLACEHOLDER "Find in book"
#define D_WEB_READ_FIND_ALL         "Find all"
#define D_WEB_READ_FIND_PREV        "Prev"
#define D_WEB_READ_FIND_NEXT        "Next"
#define D_WEB_READ_JUMP_HERE        "Jump to here"
#define D_WEB_READ_LOADING          "Loading book text..."
#define D_WEB_READ_PAGE_PLACEHOLDER "Page number"
#define D_WEB_READ_JUMP_PAGE        "Jump to page"
#define D_WEB_READ_JUMP_HINT        "Saves the next-open page directly."
#define D_WEB_READ_AND_FIND_LINK    "Read &amp; find"

// Status strings emitted by the find/jump JS. These are substituted into
// single-quoted JS string literals inside a PROGMEM <script> block, so the
// no-apostrophe / no-backslash rule from lang.h applies here too. The *_FMT
// values are expanded by window.palaFmt (src/web/chrome.cpp): %1, %2, %3 are
// positional and MAY be reordered by a translation.
#define D_WEB_READ_JS_NO_MATCHES    "No matches"
#define D_WEB_READ_JS_MATCH_FMT     "Match %1 of %2  (byte %3)"
#define D_WEB_READ_JS_ENTER_PHRASE  "Enter a phrase to find."
#define D_WEB_READ_JS_FIND_FIRST    "Find something first."
#define D_WEB_READ_JS_SAVING        "Saving..."
#define D_WEB_READ_JS_SAVED_FMT     "Saved. Open the book on the device to jump to byte %1."
#define D_WEB_READ_JS_SAVE_HTTP_FMT "Save failed: HTTP %1"
#define D_WEB_READ_JS_SAVE_FAIL_FMT "Save failed: %1"
#define D_WEB_READ_JS_ERROR         "error"
#define D_WEB_READ_JS_LOADED_FMT    "Loaded %1 bytes. Enter a phrase to find."
#define D_WEB_READ_JS_LOAD_FAILED   "Could not load book text."

// ----------------------------------------------------------------------------
//  Font family + bionic reading + reading-position retention
//  (src/web/settings.cpp). Layout-affecting settings; changes trigger the
//  reader to remap its byte-offset cursor under the new layout.
// ----------------------------------------------------------------------------
#define D_WEB_READING_INTRO         "Changing the font, family, line spacing, or bionic mode keeps your place in the current book &mdash; the device re-flows pages around the byte you're reading and lands on the page that contains it."
#define D_WEB_FONT_FAMILY_LABEL     "Font family"
#define D_WEB_FONT_FAMILY_HELVETICA "Helvetica"
#define D_WEB_FONT_FAMILY_DYSLEXIC  "OpenDyslexic"
#define D_WEB_FONT_FAMILY_HINT      "OpenDyslexic uses heavier letter shapes designed for easier scanning."
#define D_WEB_BIONIC_LABEL          "Bionic reading"
#define D_WEB_BIONIC_HINT           "Bolds the leading characters of each word to help your eyes anchor."
#define D_WEB_PARA_GAP_LABEL        "Compact paragraph gaps"
#define D_WEB_PARA_GAP_HINT         "If enabled, paragraph breaks will be reduced to half normal height allowing more lines of text to fit on a single page."
#define D_WEB_SETTINGS_APPLY_HINT   "Changes apply to the next page render."
#define D_WEB_SETTINGS_LEGACY_CONTROLS   "Enable legacy controls"

// ----------------------------------------------------------------------------

// ----------------------------------------------------------------------------
//  Screensaver editor + multi-slot manager (src/web/screensavers.cpp).
//  The editor's JS status strings are the D_WEB_SS_JS_* block at the end of
//  this section; they are concatenated straight into the PROGMEM script.
// ----------------------------------------------------------------------------
#define D_WEB_SS_TITLE              "Screensavers"
#define D_WEB_SS_SUBTITLE           "Custom sleep images, multi-slot rotation, and in-firmware bitmap editor."
#define D_WEB_SS_ROTATION_HEADING   "Rotation"
#define D_WEB_SS_ROTATION_INTRO     "Pick what shows on the e-ink each time the device sleeps. Cycle walks the populated slots in order; Shuffle picks at random without immediate repeats."
#define D_WEB_SS_MODE_LABEL         "Mode"
#define D_WEB_SS_MODE_SINGLE        "Single image only"
#define D_WEB_SS_MODE_CYCLE         "Cycle through slots"
#define D_WEB_SS_MODE_SHUFFLE       "Shuffle slots"
#define D_WEB_SS_SLOTS_POPULATED    "Populated slots: "
#define D_WEB_SS_SAVE_MODE          "Save mode"
#define D_WEB_SS_SLOTS_HEADING      "Rotation slots"
#define D_WEB_SS_SLOT_LABEL         "Slot"
#define D_WEB_SS_SLOT_EMPTY         "empty"
#define D_WEB_SS_CONFIRM_DEL_SLOT   "Delete this slot?"
#define D_WEB_SS_DOWNLOAD_ARIA      "Download screensaver"
#define D_WEB_SS_UPLOAD_ARIA        "Upload screensaver .bin"
#define D_WEB_SS_DELETE_ARIA        "Delete screensaver"
#define D_WEB_SS_ROTATE             "Rotate 90\u00b0"
#define D_WEB_SS_SINGLE_HEADING     "Single screensaver"
#define D_WEB_SS_SINGLE_ALT         "Single screensaver"
#define D_WEB_SS_CONFIRM_DEL_SINGLE "Delete the single screensaver?"
#define D_WEB_SS_NO_SINGLE          "No single screensaver uploaded. Upload via Editor."
#define D_WEB_SS_EDITOR_HEADING     "Editor"
#define D_WEB_SS_EDITOR_INTRO       "Drop an image into the editor, then upload it to a rotation slot or as the single legacy screensaver. All images render as 250&times;122 1-bit (3904 bytes)."
#define D_WEB_SS_SOURCE_IMAGE       "Source image"
#define D_WEB_SS_TOLERANCE          "Black tolerance"
#define D_WEB_SS_INVERT             "Invert black/white"
#define D_WEB_SS_PRECISE_CONTROL    "Precise control"
#define D_WEB_SS_ZOOM               "Zoom"
#define D_WEB_SS_MOVE_X             "Move X"
#define D_WEB_SS_MOVE_Y             "Move Y"
#define D_WEB_SS_PREVIEW_LABEL      "Preview (drag to move, pinch or scroll to zoom)"
#define D_WEB_SS_RESET_FIT          "Reset fit"
#define D_WEB_SS_NO_IMAGE           "No image loaded"
#define D_WEB_SS_SAVE_TO            "Save to"
#define D_WEB_SS_DST_SINGLE         "Single screensaver (/sleep.bin)"
#define D_WEB_SS_DST_AUTO_PREFIX    "Next free rotation slot (slot "
#define D_WEB_SS_DST_AUTO_SUFFIX    ")"
#define D_WEB_SS_DST_FULL           "(All rotation slots full)"
#define D_WEB_SS_DST_SLOT_PREFIX    "Rotation slot "
#define D_WEB_SS_DST_OVERWRITE      " (overwrite)"
#define D_WEB_SS_UPLOAD_EDITED      "Upload edited image"

// Screensaver upload failures. These are set on the upload handler's error
// slot and returned as the 400 body by handleScreensaverUploadDone.
// EXACT_BYTES_FMT's %d is Screensavers::SCREENSAVER_BYTES.
#define D_WEB_SS_ERR_THUMB_NOT_FOUND "Thumbnail not found"
#define D_WEB_SS_ERR_NOT_FOUND       "Screensaver not found"
#define D_WEB_SS_ERR_UPLOAD_FAILED   "Upload failed"
#define D_WEB_SS_ERR_SLOTS_FULL      "All rotation slots are full"
#define D_WEB_SS_ERR_CANT_CREATE_TMP "Cannot create temp file"
#define D_WEB_SS_ERR_IMAGE_TOO_LARGE "Image file is too large"
#define D_WEB_SS_ERR_CHOOSE_IMAGE    "Please choose an image first."
#define D_WEB_SS_ERR_EXACT_BYTES_FMT "Image must be exactly %d bytes"
#define D_WEB_SS_ERR_SAVE_SLEEP      "Failed to save sleep image"
#define D_WEB_SS_ERR_SAVE_SLOT       "Failed to save rotation slot"

// Editor JS status strings. Same single-quote / backslash restriction and
// same window.palaFmt positional %N expansion as the D_WEB_READ_JS_* block.
// The "no image" reset reuses D_WEB_SS_NO_IMAGE, which is also the initial
// server-rendered value of the same element.
#define D_WEB_SS_JS_PX_SUFFIX        " px"
#define D_WEB_SS_JS_PREVIEW_FMT      "Preview: %1x%2  threshold %3  bytes %4"
#define D_WEB_SS_JS_DECODE_FAILED    "Could not decode image."
#define D_WEB_SS_JS_READ_FAILED      "Could not read image."
#define D_WEB_SS_JS_PREVIEW_NOT_READY "Preview is not ready yet."
#define D_WEB_SS_JS_UPLOADING        "Uploading..."
#define D_WEB_SS_JS_HTTP_FMT         "HTTP %1"
#define D_WEB_SS_JS_UPLOAD_COMPLETE  "Upload complete. Refreshing..."
#define D_WEB_SS_JS_UPLOAD_FAIL_FMT  "Upload failed: %1"
#define D_WEB_SS_JS_ERROR            "error"


// Explicit boot storage recovery.
#define D_RECOVERY_RETRY "Try again"
#define D_RECOVERY_HELP "Help"
#define D_RECOVERY_ERASE "Erase storage"
#define D_RECOVERY_LOCKED "Reader is locked."
#define D_RECOVERY_UNLOCK "Hold to unlock."
#define D_RECOVERY_KEYS "Click: next; double: select"
#define D_RECOVERY_PRESERVED "Mount errors do not erase files."
#define D_RECOVERY_REFLASH "Try again or reflash firmware."
#define D_RECOVERY_BACKUP "Back up files before erasing."
#define D_RECOVERY_BACK "Double click: back"
#define D_RECOVERY_DELETE_FILES "Erase ALL books and files?"
#define D_RECOVERY_KEEP_SETTINGS "Device settings will be kept."
#define D_RECOVERY_HOLD "Select erase, then hold."
#define D_RECOVERY_CANCEL "Cancel"
#define D_RECOVERY_CONTINUE "Continue"
#define D_RECOVERY_RETRY_FAILED "Storage is still unreadable."
#define D_RECOVERY_FORMAT_FAILED "Storage initialization failed."
#define D_RECOVERY_MOUNT_FAILED "Storage still cannot mount."
#define D_RECOVERY_DIRECTORY_FAILED "Cannot create books folder."
#define D_RECOVERY_CHECKING "Checking storage..."
#define D_RECOVERY_WORKING "Initializing storage..."


// Companion connection (existing Wi-Fi upload remains available).
#define D_BLE_CHOICE_WIFI "Wi-Fi / browser"
#define D_BLE_CHOICE_APP "Bluetooth / app"
#define D_BLE_BACK "Back"
#define D_BLE_STARTING "Starting Bluetooth..."
#define D_BLE_ERROR "Bluetooth failed."
#define D_BLE_OPEN_APP "Open Pala and select Pala One."
#define D_BLE_PIN "Pairing code:"
#define D_BLE_CONNECTED "Connected."
#define D_BLE_WAITING "Waiting for the app..."

#define D_BLE_EXIT_LEGACY "Click to leave."
#define D_BLE_EXIT_STANDARD "Home action: leave."

#endif  // PALA_LANG_EN_H

// Additional literals for host adapters; firmware uses the runtime catalogs.
#define D_ABOUT_ACTION_BOOKMARK "Bookmark"
#define D_ABOUT_ACTION_LOCK "Lock"
#define D_ABOUT_ACTION_MENU "Menu"
#define D_ABOUT_ACTION_NONE "None"
#define D_ABOUT_CLICK_HOLD_PREFIX "Click + hold: "
#define D_ABOUT_CONTROLS "Controls"
#define D_ABOUT_FIRMWARE "Firmware"
#define D_ABOUT_GESTURE_HOME "3x home"
#define D_ABOUT_HOLD_PREFIX "Hold: "
#define D_ABOUT_LONG_HOLD_PREFIX "Long hold: "
#define D_ABOUT_MENU_NEXT "1x: next item"
#define D_ABOUT_MENU_OPEN "Hold: select"
#define D_ABOUT_READER_NEXT "1x: next page"
#define D_ABOUT_READER_PREVIOUS "2x: previous page"
#define D_READER_MENU_BOOKMARK "Add bookmark"
#define D_READER_MENU_CONTINUE "Continue reading · 2x"

#define D_STATS_DAY "day"

#define D_STATS_DAYS "days"

#define D_STATS_DAYS_FEW "days"

#define D_STATS_IN_ROW "in a row"

#define D_STATS_PAGE_LABEL "Pages"

#define D_STATS_PRESSES "Button presses"

#define D_STATS_RECORD_LABEL "Best"

#define D_STATS_SESSIONS_LABEL "Sessions"

#define D_WEB_HOME_BOOKS_FEW " books"

#define D_WEB_HOME_BOOKS_ONE " book"

#define D_SETTINGS_READING_MENU "Reading-focused menus"

#define D_READER_INDEX_CANCEL "Press to cancel"

#define D_ABOUT_BACK "Back"

#define D_BOOKMARKS_PREVIEW "Preview"

#define D_BOOKMARKS_READ "Read"

#define D_WEB_RESET_FAILED "Reset failed"

#define D_WEB_RESET_FAILURE_DESC "The reset did not finish. Please try again."

#define D_WEB_RESET_RESTARTING "Pala One is restarting. Open its connection mode again afterwards."

#define D_MENU_CONNECT "Connect"

// Browser display and optional gesture preferences.
#define D_WEB_BUTTONS_QUAD "Quadruple click"
#define D_WEB_STATUSBAR_LABEL "Reading progress bar"
#define D_WEB_LOCK_ICON_LABEL "Show the lock icon on the sleep screen"
#define D_WEB_SETTINGS_INVALID "Invalid display settings"

#define D_WEB_READING_DISPLAY "Reading display"

// Optional bookmark-action toggling.
#define D_WEB_BOOKMARK_TOGGLE_LABEL "Toggle existing bookmarks with the bookmark action"
#define D_TOAST_BOOKMARK_REMOVED "Bookmark removed"
#define D_TOAST_BOOKMARK_AMBIGUOUS "Multiple marks: use app/browser"
