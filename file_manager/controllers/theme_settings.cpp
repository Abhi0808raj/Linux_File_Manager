#include "controllers/theme_settings.hpp"

#include <QSettings>

namespace {

const auto kModeKey    = QStringLiteral("appearance/mode");
const auto kDensityKey = QStringLiteral("appearance/density");

} // namespace

ModeChoice parseModeChoice(const QString& name)
{
    if (name == QLatin1String("light")) return ModeChoice::Light;
    if (name == QLatin1String("dark")) return ModeChoice::Dark;
    return ModeChoice::System;
}

QString modeChoiceName(ModeChoice choice)
{
    switch (choice) {
    case ModeChoice::Light: return QStringLiteral("light");
    case ModeChoice::Dark:  return QStringLiteral("dark");
    case ModeChoice::System: break;
    }
    return QStringLiteral("system");
}

bool showsDark(ModeChoice choice, bool systemDark)
{
    return choice == ModeChoice::System ? systemDark : choice == ModeChoice::Dark;
}

ThemeChoice loadThemeChoice()
{
    QSettings settings;
    ThemeChoice choice;
    choice.mode = parseModeChoice(settings.value(kModeKey).toString());
    choice.compact = settings.value(kDensityKey).toString() == QLatin1String("compact");
    return choice;
}

void saveThemeChoice(ThemeChoice choice)
{
    QSettings settings;
    settings.setValue(kModeKey, modeChoiceName(choice.mode));
    settings.setValue(kDensityKey, choice.compact ? QStringLiteral("compact")
                                                  : QStringLiteral("comfortable"));
}

void resetThemeChoice()
{
    QSettings settings;
    settings.remove(kModeKey);
    settings.remove(kDensityKey);
}
