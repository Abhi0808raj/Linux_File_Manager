#include "controllers/theme_settings.hpp"

#include <QSettings>

namespace {

const auto kModeKey    = QStringLiteral("appearance/mode");
const auto kDensityKey = QStringLiteral("appearance/density");

} // namespace

ThemeChoice loadThemeChoice(bool systemDark)
{
    QSettings settings;
    const QString mode = settings.value(kModeKey).toString();

    ThemeChoice choice;
    if (mode == QLatin1String("dark"))
        choice.dark = true;
    else if (mode != QLatin1String("light"))
        choice.dark = systemDark;
    choice.compact = settings.value(kDensityKey).toString() == QLatin1String("compact");
    return choice;
}

void saveThemeChoice(ThemeChoice choice)
{
    QSettings settings;
    settings.setValue(kModeKey, choice.dark ? QStringLiteral("dark") : QStringLiteral("light"));
    settings.setValue(kDensityKey, choice.compact ? QStringLiteral("compact")
                                                  : QStringLiteral("comfortable"));
}
