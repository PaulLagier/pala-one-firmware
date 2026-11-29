#ifndef PALA_UI_READER_ACTIONS_H
#define PALA_UI_READER_ACTIONS_H

#include "src/hal/input.h"  // ButtonEvent::Kind

// ============================================================================
//  Reader gesture bindings
//
//  Maps Short / Double / Triple / Quad / Long / VeryLong / ClickHold to
//  reader actions and persists each choice. The input layer classifies
//  events; screens decide what the selected action means in their context.
//
//  Defaults: Short = Next, Double = Previous, Triple = Home, Quad = Dark mode,
//  Long = Menu, VeryLong = Lock, ClickHold = Bookmark.
// ============================================================================

enum ButtonAction
{
  ACTION_NONE = 0,     // No action
  ACTION_NEXT = 1,     // Next item/page
  ACTION_PREV = 2,     // Previous item/page
  ACTION_MENU = 3,  // Select current item or open book menu
  ACTION_LOCK = 4,     // Lock/unlock device
  ACTION_HOME = 5,     // Go to main menu
  ACTION_BOOKMARK = 6, // Bookmark current page
  ACTION_ROTATE = 7,   // Flip screen rotation
  ACTION_DARK_MODE = 8, // Toggle e-ink dark mode
  // Keep ACTION_DARK_MODE as the one with highest index or adjust Gestures::clamp accordingly
};

namespace Gestures {

// NVS load on boot — call once from setup() after `prefs.begin`.
void loadSettings();

// Current bound action for each remappable gesture.
ButtonAction actionShort();
ButtonAction actionDouble();
ButtonAction actionTriple();
ButtonAction actionQuad();
ButtonAction actionLong();       // plain long press (>= kDefaultLongMs, < kDefaultVeryLongMs, no preceding click)
ButtonAction actionExtraLong();  // very-long press (>= kDefaultVeryLongMs, no preceding click)
ButtonAction actionClickHold();  // short click then immediate long hold

// Apply + persist a binding. Out-of-range values clamp to ACTION_NONE.
void setActionShort(ButtonAction a);
void setActionDouble(ButtonAction a);
void setActionTriple(ButtonAction a);
void setActionQuad(ButtonAction a);
void setActionLong(ButtonAction a);
void setActionExtraLong(ButtonAction a);
void setActionClickHold(ButtonAction a);

// Returns true when `e` is a real event whose bound action equals `action`
// (never matches `ACTION_NONE` or `ButtonEvent::None`).
bool isAction(const ButtonEvent &e, ButtonAction action);

// Convenience: which action (if any) is currently bound to the gesture
// kind that just fired. Returns ACTION_NONE for non-remappable kinds
// (None). Quad defaults to toggling dark mode.
ButtonAction actionFor(ButtonEvent::Kind kind);

} // namespace Gestures

#endif  // PALA_UI_READER_ACTIONS_H
