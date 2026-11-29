#include "src/ui/screen_settings.h"
#include "src/state.h"
#include "src/ui/reader.h"
#include "src/ui/toast.h"
#include "src/ui/widgets.h"

namespace ScreenSettings {
    static bool s_screenFlipped = false;
    static bool s_batteryIndicatorsEnabled = true;
    static bool s_darkMode = false;
    static constexpr const char *kKeyScreenFlipped = "cfg_scr_flip";
    static constexpr const char *kKeyBatteryIndicators = "cfg_batt_ind";
    static constexpr const char *kKeyDarkMode = "cfg_dark_mode";

    void loadSettings() {
        s_screenFlipped = prefs.getBool(kKeyScreenFlipped, false);
        s_batteryIndicatorsEnabled = prefs.getBool(kKeyBatteryIndicators, true);
        s_darkMode = prefs.getBool(kKeyDarkMode, false);
        display.setDarkBorder(s_darkMode);
    }

    void toggleScreenRotation() {
        s_screenFlipped = !s_screenFlipped;
        Toast::show(D_TOAST_SCREEN_FLIPPED);
        prefs.putBool(kKeyScreenFlipped, s_screenFlipped);
        forceNextMenuFrameFull();
        forceNextRenderFull();
    }
    
    bool isScreenFlipped() {
        return s_screenFlipped;
    }

    void setScreenRotation(bool inverted) {
        s_screenFlipped = inverted;
        prefs.putBool(kKeyScreenFlipped, s_screenFlipped);
    }

    bool batteryIndicatorsEnabled() {
        return s_batteryIndicatorsEnabled;
    }

    void setBatteryIndicatorsEnabled(bool enabled) {
        s_batteryIndicatorsEnabled = enabled;
        prefs.putBool(kKeyBatteryIndicators, enabled);
    }

    bool darkModeEnabled() {
        return s_darkMode;
    }

    void setDarkModeEnabled(bool enabled) {
        if (s_darkMode == enabled) return;
        s_darkMode = enabled;
        prefs.putBool(kKeyDarkMode, s_darkMode);
        display.setDarkBorder(s_darkMode);
        // Polarity flip alters the whole display background; force a full
        // refresh on both menus and reader pages to clear e-ink ghosting.
        forceNextMenuFrameFull();
        forceNextRenderFull();
    }

    // cppcheck-suppress unusedFunction
    void toggleDarkMode() {
        setDarkModeEnabled(!s_darkMode);
    }
}