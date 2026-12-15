// tests/unit/test_theme_settings.cpp
//
// The saved Light/Dark/System and density choice. QCoreApplication only, settings in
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

TEST(ModeChoiceName, EachValueRoundTrips)
{
    for (ModeChoice c : {ModeChoice::Light, ModeChoice::Dark, ModeChoice::System})
        EXPECT_EQ(parseModeChoice(modeChoiceName(c)), c);
    EXPECT_EQ(modeChoiceName(ModeChoice::Light), "light");
    EXPECT_EQ(modeChoiceName(ModeChoice::Dark), "dark");
    EXPECT_EQ(modeChoiceName(ModeChoice::System), "system");
}

TEST(ModeChoiceName, MissingOrUnknownIsSystem)
{
    EXPECT_EQ(parseModeChoice(QString()), ModeChoice::System);
    EXPECT_EQ(parseModeChoice("purple"), ModeChoice::System);
    EXPECT_EQ(parseModeChoice("Dark"), ModeChoice::System);
}

TEST(ModeChoiceName, OnlySystemFollowsTheSystem)
{
    EXPECT_FALSE(showsDark(ModeChoice::Light, true));
    EXPECT_TRUE(showsDark(ModeChoice::Dark, false));
    EXPECT_TRUE(showsDark(ModeChoice::System, true));
    EXPECT_FALSE(showsDark(ModeChoice::System, false));
}

TEST_F(ThemeSettingsTest, NothingSavedIsSystemAndComfortable)
{
    const ThemeChoice c = loadThemeChoice();
    EXPECT_EQ(c.mode, ModeChoice::System);
    EXPECT_FALSE(c.compact);
}

TEST_F(ThemeSettingsTest, RoundTripsEveryModeAndDensity)
{
    for (ModeChoice mode : {ModeChoice::Light, ModeChoice::Dark, ModeChoice::System}) {
        for (bool compact : {false, true}) {
            saveThemeChoice({mode, compact});
            const ThemeChoice c = loadThemeChoice();
            EXPECT_EQ(c.mode, mode);
            EXPECT_EQ(c.compact, compact);
        }
    }
}

// Users who saved a choice before this code moved must keep it.
TEST_F(ThemeSettingsTest, UsesTheExistingKeysAndValues)
{
    saveThemeChoice({ModeChoice::Dark, true});
    QSettings s;
    EXPECT_EQ(s.value("appearance/mode").toString(), "dark");
    EXPECT_EQ(s.value("appearance/density").toString(), "compact");

    s.setValue("appearance/mode", "light");
    s.setValue("appearance/density", "comfortable");
    s.sync();
    const ThemeChoice c = loadThemeChoice();
    EXPECT_EQ(c.mode, ModeChoice::Light);
    EXPECT_FALSE(c.compact);
}

TEST_F(ThemeSettingsTest, UnknownValuesFallBackToSystemAndComfortable)
{
    QSettings s;
    s.setValue("appearance/mode", "purple");
    s.setValue("appearance/density", "tiny");
    s.sync();
    EXPECT_EQ(loadThemeChoice().mode, ModeChoice::System);
    EXPECT_FALSE(loadThemeChoice().compact);
}

TEST_F(ThemeSettingsTest, ResetRemovesBothKeysOnly)
{
    QSettings s;
    s.setValue("appearance/other", "kept");
    saveThemeChoice({ModeChoice::Dark, true});
    resetThemeChoice();
    EXPECT_FALSE(s.contains("appearance/mode"));
    EXPECT_FALSE(s.contains("appearance/density"));
    EXPECT_EQ(s.value("appearance/other").toString(), "kept");
    EXPECT_EQ(loadThemeChoice().mode, ModeChoice::System);
}

} // namespace
