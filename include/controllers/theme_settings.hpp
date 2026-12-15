#pragma once

#include <QString>

// The user's color choice. The order is the Settings panel's index (0, 1, 2).
enum class ModeChoice { Light, Dark, System };

// Mode and density as saved in QSettings
// (appearance/mode = "light"|"dark"|"system", appearance/density = "comfortable"|"compact").
struct ThemeChoice {
    ModeChoice mode = ModeChoice::System;
    bool compact = false;
};

// Pure rules. A missing or unknown name is System.
ModeChoice parseModeChoice(const QString& name);
QString modeChoiceName(ModeChoice choice);
// Whether to show dark: System follows systemDark.
bool showsDark(ModeChoice choice, bool systemDark);

ThemeChoice loadThemeChoice();
void saveThemeChoice(ThemeChoice choice);
// Forgets the saved mode and density, so the next load gives the defaults.
void resetThemeChoice();
