// tests/unit/test_theme.cpp
// Theme turns docs/design/tokens.json into a stylesheet, palette, font and
// metrics. These tests use a fresh Theme per test (not Theme::instance())
// loaded from the same built-in resources the app uses.

#include <gtest/gtest.h>

#include <QApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>

#include "gui/theme.hpp"

class ThemeTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        if (!QCoreApplication::instance()) {
            static int   argc = 0;
            static char* argv[] = {nullptr};
            new QApplication(argc, argv);
        }
    }

    void SetUp() override {
        QString error;
        ASSERT_TRUE(theme_.load(Theme::defaultTokensPath(), Theme::defaultTemplatePath(), &error))
            << error.toStdString();

        QFile f(Theme::defaultTokensPath());
        ASSERT_TRUE(f.open(QIODevice::ReadOnly));
        tokens_ = QJsonDocument::fromJson(f.readAll()).object();
    }

    QColor tokenColor(const char* role, const char* mode) const {
        return QColor(tokens_.value("colors").toObject().value(role).toObject()
                          .value(mode).toString());
    }

    int densityValue(const char* density, const char* name) const {
        return tokens_.value("density").toObject().value(density).toObject()
                   .value(name).toInt();
    }

    Theme theme_;
    QJsonObject tokens_;
};

namespace {
const Theme::Mode kModes[] = {Theme::Mode::Light, Theme::Mode::Dark};
const Theme::Density kDensities[] = {Theme::Density::Comfortable, Theme::Density::Compact};
} // namespace

TEST_F(ThemeTest, InstanceLoadsBuiltInTokens) {
    EXPECT_TRUE(Theme::instance().isLoaded());
}

TEST_F(ThemeTest, EveryPlaceholderResolvesInAllFourCombinations) {
    for (auto mode : kModes) {
        for (auto density : kDensities) {
            theme_.setMode(mode);
            theme_.setDensity(density);
            QStringList unresolved;
            const QString qss = theme_.styleSheet(&unresolved);
            EXPECT_TRUE(unresolved.isEmpty())
                << "unresolved: " << unresolved.join(", ").toStdString();
            EXPECT_FALSE(qss.contains("{{"));
            EXPECT_FALSE(qss.isEmpty());
        }
    }
}

TEST_F(ThemeTest, ColorsFollowMode) {
    theme_.setMode(Theme::Mode::Light);
    EXPECT_EQ(theme_.color("surface"), tokenColor("surface", "light"));
    const QString lightQss = theme_.styleSheet();

    theme_.setMode(Theme::Mode::Dark);
    EXPECT_EQ(theme_.color("surface"), tokenColor("surface", "dark"));
    EXPECT_NE(theme_.styleSheet(), lightQss);
    EXPECT_TRUE(theme_.styleSheet().contains(tokenColor("primary", "dark").name().toUpper()));
}

TEST_F(ThemeTest, UnknownRoleIsInvalid) {
    EXPECT_FALSE(theme_.color("no-such-role").isValid());
}

TEST_F(ThemeTest, MetricsFollowDensity) {
    theme_.setDensity(Theme::Density::Comfortable);
    EXPECT_EQ(theme_.metrics().rowHeight, densityValue("comfortable", "rowHeight"));
    EXPECT_EQ(theme_.metrics().controlHeight, densityValue("comfortable", "controlHeight"));
    const QString comfortableQss = theme_.styleSheet();

    theme_.setDensity(Theme::Density::Compact);
    EXPECT_EQ(theme_.metrics().rowHeight, densityValue("compact", "rowHeight"));
    EXPECT_EQ(theme_.metrics().navHeight, densityValue("compact", "navHeight"));
    EXPECT_NE(theme_.styleSheet(), comfortableQss);
}

TEST_F(ThemeTest, SetModeAndDensityEmitChangedOnlyOnRealChange) {
    theme_.setMode(Theme::Mode::Light);
    theme_.setDensity(Theme::Density::Comfortable);
    QSignalSpy spy(&theme_, &Theme::changed);

    theme_.setMode(Theme::Mode::Light);
    theme_.setDensity(Theme::Density::Comfortable);
    EXPECT_EQ(spy.count(), 0);

    theme_.setMode(Theme::Mode::Dark);
    theme_.setDensity(Theme::Density::Compact);
    EXPECT_EQ(spy.count(), 2);
}

TEST_F(ThemeTest, ModeChoiceIsKeptApartFromTheShownMode) {
    theme_.setModeChoice(ModeChoice::Dark);
    EXPECT_EQ(theme_.modeChoice(), ModeChoice::Dark);
    EXPECT_EQ(theme_.mode(), Theme::Mode::Dark);

    QSignalSpy spy(&theme_, &Theme::changed);
    theme_.setModeChoice(ModeChoice::System);
    EXPECT_EQ(theme_.modeChoice(), ModeChoice::System);
    EXPECT_EQ(spy.count(), 1);

    theme_.setMode(Theme::Mode::Light);
    EXPECT_EQ(theme_.modeChoice(), ModeChoice::Light);
}

TEST_F(ThemeTest, StateLayerSuffixProducesTranslucentColor) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const QString path = dir.filePath("t.qss.in");
    QFile f(path);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    f.write("a { color: {{color.on-surface|hover}}; }");
    f.close();

    Theme t;
    ASSERT_TRUE(t.load(Theme::defaultTokensPath(), path));
    const QColor c = tokenColor("on-surface", "light");
    const QString expected = QString("a { color: rgba(%1, %2, %3, %4); }")
        .arg(c.red()).arg(c.green()).arg(c.blue())
        .arg(QString::number(t.opacity("hoverOpacity"), 'f', 3));
    EXPECT_EQ(t.styleSheet(), expected);
}

TEST_F(ThemeTest, BadPlaceholdersAreReported) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const QString path = dir.filePath("t.qss.in");
    QFile f(path);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    // unknown role, off-scale spacing, state layer on a non-color
    f.write("a { color: {{color.nope}}; margin: {{space.7}}; border-radius: {{radius.small|hover}}; }");
    f.close();

    Theme t;
    ASSERT_TRUE(t.load(Theme::defaultTokensPath(), path));
    QStringList unresolved;
    t.styleSheet(&unresolved);
    EXPECT_EQ(unresolved, (QStringList{"color.nope", "space.7", "radius.small|hover"}));
}

TEST_F(ThemeTest, PillRadiusIsHalfTheControlHeight) {
    for (auto density : kDensities) {
        theme_.setDensity(density);
        EXPECT_EQ(theme_.resolveLength("radius.pill"), theme_.metrics().controlHeight / 2);
    }
    EXPECT_EQ(theme_.resolveLength("radius.medium"), theme_.radius("medium"));
}

TEST_F(ThemeTest, SpaceSnapsToScale) {
    EXPECT_EQ(theme_.space(8), 8);
    EXPECT_EQ(theme_.space(7), 8);
}

TEST_F(ThemeTest, PaletteUsesRolesAndDisabledOpacity) {
    for (auto mode : kModes) {
        theme_.setMode(mode);
        const char* m = mode == Theme::Mode::Dark ? "dark" : "light";
        const QPalette p = theme_.palette();
        EXPECT_EQ(p.color(QPalette::Active, QPalette::Window), tokenColor("surface", m));
        EXPECT_EQ(p.color(QPalette::Active, QPalette::Text), tokenColor("on-surface", m));
        const QColor disabled = p.color(QPalette::Disabled, QPalette::Text);
        EXPECT_NEAR(disabled.alphaF(), theme_.opacity("disabledContentOpacity"), 0.01);
    }
}

TEST_F(ThemeTest, FontUsesTypographyTokens) {
    const QFont body = theme_.font("Body");
    const QJsonObject typo = tokens_.value("typography").toObject();
    EXPECT_EQ(body.family(), typo.value("family").toString());
    EXPECT_EQ(body.pixelSize(),
              typo.value("styles").toObject().value("Body").toArray().at(0).toInt());
}

TEST_F(ThemeTest, LoadFailsCleanlyOnMissingFile) {
    Theme t;
    QString error;
    EXPECT_FALSE(t.load("/nonexistent/tokens.json", Theme::defaultTemplatePath(), &error));
    EXPECT_FALSE(t.isLoaded());
    EXPECT_FALSE(error.isEmpty());
}
