// tests/unit/test_theme_settings.cpp
//
// The saved Light/Dark and density choice. QCoreApplication only, settings in
// a temporary folder, never the developer's real preferences.

#include <gtest/gtest.h>

#include <QCoreApplication>
#include <QSettings>
#include <QTemporaryDir>

#include "controllers/theme_settings.hpp"

namespace {

class ThemeSettingsTest : public ::testing::Test {
protected:
    static void SetUpTestSuite()
    {
        if (!QCoreApplication::instance()) {
            static int argc = 0;
            static char* argv[] = {nullptr};
            new QCoreApplication(argc, argv);
        }
        settingsDir_ = new QTemporaryDir;
        QCoreApplication::setOrganizationName(QStringLiteral("FileManagerTests"));
        QCoreApplication::setApplicationName(QStringLiteral("theme_settings"));
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir_->path());
    }

    static void TearDownTestSuite()
    {
        delete settingsDir_;
        settingsDir_ = nullptr;
    }

    void SetUp() override { QSettings().clear(); }

    static inline QTemporaryDir* settingsDir_ = nullptr;
};

TEST_F(ThemeSettingsTest, NothingSavedFollowsTheSystemAndIsComfortable)
{
    EXPECT_FALSE(loadThemeChoice(false).dark);
    EXPECT_TRUE(loadThemeChoice(true).dark);
    EXPECT_FALSE(loadThemeChoice(true).compact);
}

TEST_F(ThemeSettingsTest, SavedModeWinsOverTheSystem)
{
    saveThemeChoice({false, false});
    EXPECT_FALSE(loadThemeChoice(true).dark);
    saveThemeChoice({true, false});
    EXPECT_TRUE(loadThemeChoice(false).dark);
}

TEST_F(ThemeSettingsTest, RoundTripsDensity)
{
    saveThemeChoice({false, true});
    EXPECT_TRUE(loadThemeChoice(false).compact);
    saveThemeChoice({false, false});
    EXPECT_FALSE(loadThemeChoice(false).compact);
}

// Users who saved a choice before this code moved must keep it.
TEST_F(ThemeSettingsTest, UsesTheExistingKeysAndValues)
{
    saveThemeChoice({true, true});
    QSettings s;
    EXPECT_EQ(s.value("appearance/mode").toString(), "dark");
    EXPECT_EQ(s.value("appearance/density").toString(), "compact");

    s.setValue("appearance/mode", "light");
    s.setValue("appearance/density", "comfortable");
    s.sync();
    const ThemeChoice c = loadThemeChoice(true);
    EXPECT_FALSE(c.dark);
    EXPECT_FALSE(c.compact);
}

TEST_F(ThemeSettingsTest, UnknownValuesFallBackToSystemAndComfortable)
{
    QSettings s;
    s.setValue("appearance/mode", "purple");
    s.setValue("appearance/density", "tiny");
    s.sync();
    EXPECT_TRUE(loadThemeChoice(true).dark);
    EXPECT_FALSE(loadThemeChoice(true).compact);
}

} // namespace
