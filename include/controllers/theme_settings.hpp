#pragma once

// Light/Dark and Comfortable/Compact as saved in QSettings
// (appearance/mode = "light"|"dark", appearance/density = "comfortable"|"compact").
struct ThemeChoice {
    bool dark = false;
    bool compact = false;
};

// systemDark is used when no mode has been saved yet.
ThemeChoice loadThemeChoice(bool systemDark);
void saveThemeChoice(ThemeChoice choice);
