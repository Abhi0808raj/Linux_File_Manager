#pragma once

#include <QColor>
#include <QFont>
#include <QHash>
#include <QIcon>
#include <QJsonObject>
#include <QObject>
#include <QPalette>
#include <QPointF>
#include <QString>
#include <QStringList>
#include <QVector>

#include <optional>

#include "controllers/theme_settings.hpp"

class QApplication;

/**
 * Theme turns the design tokens (docs/design/tokens.json) into what Qt
 * understands: a stylesheet, a QPalette, an application font and layout
 * metrics. Qt stylesheets have no CSS variables, so the stylesheet is a
 * template (resources/theme/theme.qss.in) whose placeholders Theme fills.
 *
 * Mode (Light/Dark) and Density (Comfortable/Compact) are independent and
 * can change at runtime: setModeChoice()/setMode()/setDensity() emit
 * changed(), and the owner re-applies the theme. The user's choice
 * (Light/Dark/System) is kept apart from the shown mode; while it is
 * System, the shown mode follows the desktop's color scheme live. Widgets that size themselves in C++ (row
 * heights, icon sizes) also listen to changed() and re-read metrics().
 *
 * Placeholder syntax in the template, written {{token}}:
 *   color.<role>                 colors.<role> for the current mode
 *   color.<role>|<state>         same color at stateLayer.<state>Opacity,
 *                                e.g. color.on-surface|hover
 *   space.<n>                    n px; n must be on the spacing scale
 *   radius.<name>                radius.<name> px; radius.pill is capped at
 *                                half of density.controlHeight (Qt draws
 *                                square corners for larger radii)
 *   density.<name>               density.<current>.<name> px
 *   focus.ringWidth | ringOffset px;  focus.ringColor  -> color
 *   selection.indicatorWidth     px;  selection.<other> -> color
 *   icons.grid                   px;  icons.defaultColor -> color
 *   font.family                  typography.family, quoted
 *   type.<Style>.size|lineHeight px;  type.<Style>.weight -> 100..900
 * The |<state> suffix works on anything that resolves to a color.
 */
class Theme : public QObject {
    Q_OBJECT

public:
    enum class Mode { Light, Dark };
    Q_ENUM(Mode)

    enum class Density { Comfortable, Compact };
    Q_ENUM(Density)

    struct Metrics {
        int rowHeight = 0;
        int controlHeight = 0;
        int navHeight = 0;
        int iconSize = 0;
        int focusRingWidth = 0;
        int focusRingOffset = 0;
        int selectionIndicatorWidth = 0;
    };

    explicit Theme(QObject* parent = nullptr);

    /// Application-wide theme. Loads the built-in tokens and template on
    /// first use, so it works in tests as well as in the app.
    static Theme& instance();

    static QString defaultTokensPath();
    static QString defaultTemplatePath();

    /// Loads tokens and template. Returns false (and fills *error) if a
    /// file is missing or the tokens are malformed; the theme is then
    /// left unchanged.
    bool load(const QString& tokensPath, const QString& templatePath,
              QString* error = nullptr);
    bool isLoaded() const { return loaded_; }

    /// The mode on screen. With ModeChoice::System this is the system's.
    Mode mode() const { return mode_; }
    Density density() const { return density_; }
    ModeChoice modeChoice() const { return choice_; }
    void setModeChoice(ModeChoice choice);
    /// Same as setModeChoice(Light or Dark).
    void setMode(Mode mode);
    void setDensity(Density density);

    /// Restores the mode choice and density from QSettings (missing means
    /// System and Comfortable). Emits changed() if anything differs, so it
    /// also re-applies defaults after resetThemeChoice().
    void restoreSettings();
    void saveSettings() const;

    // --- Token access -----------------------------------------------------
    /// Color role for the current mode. Invalid QColor if unknown.
    QColor color(const QString& role) const;
    QColor color(const QString& role, Mode mode) const;
    /// Any color placeholder the stylesheet accepts, without braces:
    /// "color.primary", "selection.fill", "color.on-surface|hover".
    /// Invalid QColor if it does not resolve to a color.
    QColor resolveColor(const QString& key) const;
    /// Any length placeholder the stylesheet accepts, as px: "space.8",
    /// "radius.medium", "density.rowHeight", "type.Body.lineHeight".
    /// 0 if it does not resolve to a length.
    int resolveLength(const QString& key) const;
    /// stateLayer.<name>, e.g. "hoverOpacity". 1.0 if unknown.
    qreal opacity(const QString& name) const;
    /// radius.<name> in px. 0 if unknown.
    int radius(const QString& name) const;
    /// Returns px if it is on the spacing scale; otherwise warns and
    /// returns the nearest scale value.
    int space(int px) const;
    const QVector<int>& spacingScale() const { return spacing_; }
    Metrics metrics() const;
    /// typography.styles.<style>, e.g. "Body", "Label", "Caption".
    QFont font(const QString& style) const;

    /// elevation.<name> drop shadow, e.g. "overlay". Zero blur if unknown.
    struct Shadow {
        QPointF offset;
        qreal blur = 0;
        QColor color;
    };
    Shadow elevation(const QString& name) const;

    /// A design icon from :/icons/fm/<name>.svg drawn in a color role.
    /// The color is read when the icon is drawn, so icons follow mode
    /// changes without being recreated. Disabled icons use on-surface at
    /// stateLayer.disabledContentOpacity. rotation is in degrees
    /// (clockwise); mirrored flips horizontally (e.g. chevron_right ->
    /// back). Needs Qt's SVG image plugin at runtime (qtsvg).
    static QIcon icon(const QString& name,
                      const QString& role = QStringLiteral("on-surface-variant"),
                      int rotation = 0, bool mirrored = false);

    // --- Generated output -------------------------------------------------
    /// Fills the template. Placeholders that cannot be resolved are left
    /// in place and listed in *unresolved.
    QString styleSheet(QStringList* unresolved = nullptr) const;
    QPalette palette() const;

    /// Registers the bundled fonts (:/theme/fonts/*.ttf) once. Returns
    /// true if typography.family is available afterwards.
    bool registerFonts();

    /// Sets style (Fusion, once), palette, font and stylesheet on app.
    void apply(QApplication& app);

signals:
    void changed();

private:
    struct ResolvedToken {
        QString text;
        std::optional<QColor> color;
    };

    std::optional<ResolvedToken> resolve(const QString& key) const;
    std::optional<QColor> resolveColorRef(const QString& role) const;
    static QString cssColor(const QColor& c);
    static QString px(int value) { return QString::number(value) + QStringLiteral("px"); }
    static int weightValue(const QString& name);
    QJsonObject densityObject() const;
    void show(ModeChoice choice, Density density);

    bool loaded_ = false;
    bool styleApplied_ = false;
    Mode mode_ = Mode::Light;
    ModeChoice choice_ = ModeChoice::Light;
    Density density_ = Density::Comfortable;

    QJsonObject tokens_;
    QString template_;
    QHash<QString, QColor> light_;
    QHash<QString, QColor> dark_;
    QVector<int> spacing_;
};
