#include "gui/theme.hpp"

#include "controllers/theme_settings.hpp"

#include <QApplication>
#include <QBuffer>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QIconEngine>
#include <QImageReader>
#include <QPainter>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QStyleFactory>
#include <QStyleHints>

#include <cstdlib>

namespace {

QString densityName(Theme::Density d) {
    return d == Theme::Density::Compact ? QStringLiteral("compact")
                                        : QStringLiteral("comfortable");
}

bool readFile(const QString& path, QByteArray* out, QString* error) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        if (error) *error = QStringLiteral("Cannot open %1: %2").arg(path, f.errorString());
        return false;
    }
    *out = f.readAll();
    return true;
}

// Draws a single-color design SVG in a theme color role. The SVG's stroke
// and fill colors are replaced with the role's color at draw time.
class ThemedSvgIconEngine : public QIconEngine {
public:
    ThemedSvgIconEngine(QString name, QString role, int rotation, bool mirrored)
        : name_(std::move(name)), role_(std::move(role)),
          rotation_(rotation), mirrored_(mirrored) {}

    QIconEngine* clone() const override { return new ThemedSvgIconEngine(*this); }
    QString key() const override { return QStringLiteral("fm-themed-svg"); }

    QSize actualSize(const QSize& size, QIcon::Mode, QIcon::State) override { return size; }

    void paint(QPainter* painter, const QRect& rect, QIcon::Mode mode, QIcon::State state) override {
        const qreal dpr = painter->device() ? painter->device()->devicePixelRatioF() : 1.0;
        painter->drawPixmap(rect, scaledPixmap(rect.size(), mode, state, dpr));
    }

    QPixmap pixmap(const QSize& size, QIcon::Mode mode, QIcon::State state) override {
        return scaledPixmap(size, mode, state, 1.0);
    }

    QPixmap scaledPixmap(const QSize& size, QIcon::Mode mode, QIcon::State, qreal scale) override {
        const Theme& theme = Theme::instance();
        QColor color = theme.color(role_);
        if (mode == QIcon::Disabled) {
            color = theme.color(QStringLiteral("on-surface"));
            color.setAlphaF(theme.opacity(QStringLiteral("disabledContentOpacity")));
        }
        if (!color.isValid() || size.isEmpty()) return QPixmap();

        const QSize pixelSize = size * scale;
        const QString cacheKey = QStringLiteral("%1x%2/%3")
            .arg(pixelSize.width()).arg(pixelSize.height()).arg(color.rgba(), 0, 16);
        if (cacheKey_ == cacheKey) return cached_;

        QImage image = render(pixelSize, color);
        if (rotation_ != 0 || mirrored_) {
            QTransform t;
            if (mirrored_) t.scale(-1, 1);
            if (rotation_ != 0) t.rotate(rotation_);
            image = image.transformed(t, Qt::SmoothTransformation);
        }
        QPixmap pm = QPixmap::fromImage(image);
        pm.setDevicePixelRatio(scale);
        cacheKey_ = cacheKey;
        cached_ = pm;
        return pm;
    }

private:
    QImage render(const QSize& pixelSize, const QColor& color) const {
        QFile f(QStringLiteral(":/icons/fm/%1.svg").arg(name_));
        if (!f.open(QIODevice::ReadOnly)) {
            qWarning() << "Theme: no icon named" << name_;
            return QImage();
        }
        QString svg = QString::fromUtf8(f.readAll());
        static const QRegularExpression paint(QStringLiteral(R"re((stroke|fill)="(?!none)[^"]*")re"));
        svg.replace(paint, QStringLiteral(R"(\1="%1")").arg(color.name(QColor::HexRgb)));

        QByteArray bytes = svg.toUtf8();
        QBuffer buffer(&bytes);
        QImageReader reader(&buffer, "svg");
        reader.setScaledSize(pixelSize);
        QImage image = reader.read();
        if (image.isNull()) {
            static bool warned = false;
            if (!warned) {
                warned = true;
                qWarning().noquote() << "Theme: cannot draw SVG icons (" << reader.errorString()
                                     << "). Install Qt's SVG module (qtsvg).";
            }
            return image;
        }
        if (color.alpha() < 255) {
            QImage faded(image.size(), QImage::Format_ARGB32_Premultiplied);
            faded.fill(Qt::transparent);
            QPainter p(&faded);
            p.setOpacity(color.alphaF());
            p.drawImage(0, 0, image);
            p.end();
            image = faded;
        }
        return image;
    }

    QString name_;
    QString role_;
    int rotation_ = 0;
    bool mirrored_ = false;
    QString cacheKey_;
    QPixmap cached_;
};

} // namespace

QIcon Theme::icon(const QString& name, const QString& role, int rotation, bool mirrored)
{
    return QIcon(new ThemedSvgIconEngine(name, role, rotation, mirrored));
}

namespace {

bool systemIsDark()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
#else
    return false;
#endif
}

} // namespace

Theme::Theme(QObject* parent)
    : QObject(parent)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    // styleHints() needs a QGuiApplication; without one there is no system scheme to follow.
    if (qGuiApp)
        connect(qGuiApp->styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
            if (choice_ == ModeChoice::System) show(choice_, density_);
        });
#endif
}

Theme& Theme::instance()
{
    static Theme* theme = [] {
        auto* t = new Theme;
        QString error;
        if (!t->load(defaultTokensPath(), defaultTemplatePath(), &error))
            qCritical().noquote() << "Theme:" << error;
        return t;
    }();
    return *theme;
}

QString Theme::defaultTokensPath()   { return QStringLiteral(":/theme/tokens.json"); }
QString Theme::defaultTemplatePath() { return QStringLiteral(":/theme/theme.qss.in"); }

bool Theme::load(const QString& tokensPath, const QString& templatePath, QString* error)
{
    QByteArray tokenBytes;
    QByteArray templateBytes;
    if (!readFile(tokensPath, &tokenBytes, error) || !readFile(templatePath, &templateBytes, error))
        return false;

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(tokenBytes, &parseError);
    if (!doc.isObject()) {
        if (error) *error = QStringLiteral("%1: %2").arg(tokensPath, parseError.errorString());
        return false;
    }
    const QJsonObject root = doc.object();

    // Colors: every role needs a valid light and dark value.
    QHash<QString, QColor> light;
    QHash<QString, QColor> dark;
    const QJsonObject colors = root.value(QStringLiteral("colors")).toObject();
    if (colors.isEmpty()) {
        if (error) *error = QStringLiteral("%1: no colors").arg(tokensPath);
        return false;
    }
    for (auto it = colors.begin(); it != colors.end(); ++it) {
        const QJsonObject pair = it.value().toObject();
        const QColor l(pair.value(QStringLiteral("light")).toString());
        const QColor d(pair.value(QStringLiteral("dark")).toString());
        if (!l.isValid() || !d.isValid()) {
            if (error) *error = QStringLiteral("%1: color '%2' needs valid light and dark values")
                                    .arg(tokensPath, it.key());
            return false;
        }
        light.insert(it.key(), l);
        dark.insert(it.key(), d);
    }

    QVector<int> spacing;
    for (const QJsonValue& v : root.value(QStringLiteral("spacing")).toArray())
        spacing.append(v.toInt());
    if (spacing.isEmpty()) {
        if (error) *error = QStringLiteral("%1: no spacing scale").arg(tokensPath);
        return false;
    }

    for (const char* group : {"density", "radius", "stateLayer", "typography"}) {
        if (!root.value(QLatin1String(group)).isObject()) {
            if (error) *error = QStringLiteral("%1: missing '%2'").arg(tokensPath, QLatin1String(group));
            return false;
        }
    }

    tokens_   = root;
    template_ = QString::fromUtf8(templateBytes);
    light_    = std::move(light);
    dark_     = std::move(dark);
    spacing_  = std::move(spacing);
    loaded_   = true;
    return true;
}

// ---------------------------------------------------------------------------
// Mode, density, settings
// ---------------------------------------------------------------------------

void Theme::show(ModeChoice choice, Density density)
{
    const Mode mode = showsDark(choice, systemIsDark()) ? Mode::Dark : Mode::Light;
    if (choice_ == choice && mode_ == mode && density_ == density) return;
    choice_  = choice;
    mode_    = mode;
    density_ = density;
    emit changed();
}

void Theme::setModeChoice(ModeChoice choice)
{
    show(choice, density_);
}

void Theme::setMode(Mode mode)
{
    show(mode == Mode::Dark ? ModeChoice::Dark : ModeChoice::Light, density_);
}

void Theme::setDensity(Density density)
{
    show(choice_, density);
}

void Theme::restoreSettings()
{
    const ThemeChoice saved = loadThemeChoice();
    show(saved.mode, saved.compact ? Density::Compact : Density::Comfortable);
}

void Theme::saveSettings() const
{
    saveThemeChoice({choice_, density_ == Density::Compact});
}

// ---------------------------------------------------------------------------
// Token access
// ---------------------------------------------------------------------------

QColor Theme::color(const QString& role) const
{
    return color(role, mode_);
}

QColor Theme::color(const QString& role, Mode mode) const
{
    const auto& table = mode == Mode::Dark ? dark_ : light_;
    return table.value(role);
}

QColor Theme::resolveColor(const QString& key) const
{
    const auto r = resolve(key);
    return (r && r->color) ? *r->color : QColor();
}

int Theme::resolveLength(const QString& key) const
{
    const auto r = resolve(key);
    if (!r || r->color || !r->text.endsWith(QStringLiteral("px"))) return 0;
    return r->text.chopped(2).toInt();
}

qreal Theme::opacity(const QString& name) const
{
    const QJsonValue v = tokens_.value(QStringLiteral("stateLayer")).toObject().value(name);
    return v.isDouble() ? v.toDouble() : 1.0;
}

int Theme::radius(const QString& name) const
{
    return tokens_.value(QStringLiteral("radius")).toObject().value(name).toInt();
}

Theme::Shadow Theme::elevation(const QString& name) const
{
    const QJsonObject e = tokens_.value(QStringLiteral("elevation")).toObject()
                                 .value(name).toObject();
    Shadow shadow;
    if (e.isEmpty())
        return shadow;
    shadow.offset = QPointF(e.value(QStringLiteral("x")).toDouble(),
                            e.value(QStringLiteral("y")).toDouble());
    shadow.blur = e.value(QStringLiteral("blur")).toDouble();
    shadow.color = QColor(e.value(QStringLiteral("color")).toString());
    shadow.color.setAlphaF(e.value(QStringLiteral("opacity")).toDouble(1.0));
    return shadow;
}

int Theme::space(int px) const
{
    if (spacing_.isEmpty() || spacing_.contains(px)) return px;
    int nearest = spacing_.first();
    for (int s : spacing_)
        if (std::abs(s - px) < std::abs(nearest - px)) nearest = s;
    qWarning() << "Theme: spacing" << px << "is not on the scale; using" << nearest;
    return nearest;
}

QJsonObject Theme::densityObject() const
{
    return tokens_.value(QStringLiteral("density")).toObject()
                  .value(densityName(density_)).toObject();
}

Theme::Metrics Theme::metrics() const
{
    const QJsonObject d = densityObject();
    const QJsonObject focus = tokens_.value(QStringLiteral("focus")).toObject();
    const QJsonObject selection = tokens_.value(QStringLiteral("selection")).toObject();
    const QJsonObject icons = tokens_.value(QStringLiteral("icons")).toObject();

    Metrics m;
    m.rowHeight               = d.value(QStringLiteral("rowHeight")).toInt();
    m.controlHeight           = d.value(QStringLiteral("controlHeight")).toInt();
    m.navHeight               = d.value(QStringLiteral("navHeight")).toInt();
    m.iconSize                = icons.value(QStringLiteral("grid")).toInt();
    m.focusRingWidth          = focus.value(QStringLiteral("ringWidth")).toInt();
    m.focusRingOffset         = focus.value(QStringLiteral("ringOffset")).toInt();
    m.selectionIndicatorWidth = selection.value(QStringLiteral("indicatorWidth")).toInt();
    return m;
}

int Theme::weightValue(const QString& name)
{
    static const QHash<QString, int> weights = {
        {QStringLiteral("Thin"), 100},     {QStringLiteral("ExtraLight"), 200},
        {QStringLiteral("Light"), 300},    {QStringLiteral("Regular"), 400},
        {QStringLiteral("Medium"), 500},   {QStringLiteral("SemiBold"), 600},
        {QStringLiteral("Bold"), 700},     {QStringLiteral("ExtraBold"), 800},
        {QStringLiteral("Black"), 900},
    };
    return weights.value(name, 0);
}

QFont Theme::font(const QString& style) const
{
    const QJsonObject typography = tokens_.value(QStringLiteral("typography")).toObject();
    const QJsonArray spec = typography.value(QStringLiteral("styles")).toObject()
                                      .value(style).toArray();
    QFont f(typography.value(QStringLiteral("family")).toString());
    if (spec.size() >= 3) {
        f.setPixelSize(spec.at(0).toInt());
        if (const int w = weightValue(spec.at(2).toString()))
            f.setWeight(QFont::Weight(w));
    } else {
        qWarning() << "Theme: unknown text style" << style;
    }
    return f;
}

// ---------------------------------------------------------------------------
// Placeholder resolution
// ---------------------------------------------------------------------------

QString Theme::cssColor(const QColor& c)
{
    if (c.alpha() == 255)
        return c.name(QColor::HexRgb).toUpper();
    // Qt's CSS parser treats an alpha <= 1 as a fraction (Qt 6.2 and later).
    return QStringLiteral("rgba(%1, %2, %3, %4)")
        .arg(c.red()).arg(c.green()).arg(c.blue())
        .arg(QString::number(c.alphaF(), 'f', 3));
}

std::optional<QColor> Theme::resolveColorRef(const QString& role) const
{
    const QColor c = color(role);
    if (!c.isValid()) return std::nullopt;
    return c;
}

std::optional<Theme::ResolvedToken> Theme::resolve(const QString& key) const
{
    // Optional state-layer suffix: color.on-surface|hover
    QString base = key;
    QString state;
    const int bar = key.indexOf(QLatin1Char('|'));
    if (bar >= 0) {
        base  = key.left(bar);
        state = key.mid(bar + 1);
    }

    const int dot = base.indexOf(QLatin1Char('.'));
    if (dot <= 0) return std::nullopt;
    const QString group = base.left(dot);
    const QString name  = base.mid(dot + 1);

    auto asPx = [&](const QJsonValue& v) -> std::optional<ResolvedToken> {
        if (!v.isDouble()) return std::nullopt;
        return ResolvedToken{px(v.toInt()), std::nullopt};
    };
    auto asColorRef = [&](const QJsonValue& v) -> std::optional<ResolvedToken> {
        const auto c = resolveColorRef(v.toString());
        if (!c) return std::nullopt;
        return ResolvedToken{QString(), c};
    };

    std::optional<ResolvedToken> result;

    if (group == QLatin1String("color")) {
        if (const auto c = resolveColorRef(name)) result = ResolvedToken{QString(), c};
    } else if (group == QLatin1String("space")) {
        bool ok = false;
        const int value = name.toInt(&ok);
        if (ok && spacing_.contains(value)) result = ResolvedToken{px(value), std::nullopt};
    } else if (group == QLatin1String("radius")) {
        const QJsonValue v = tokens_.value(QStringLiteral("radius")).toObject().value(name);
        if (name == QLatin1String("pill") && v.isDouble()) {
            // Qt stylesheets draw square corners when a radius exceeds half
            // the widget's height, so "pill" (999) becomes half a control.
            const int half = densityObject().value(QStringLiteral("controlHeight")).toInt() / 2;
            result = ResolvedToken{px(qMin(v.toInt(), half)), std::nullopt};
        } else {
            result = asPx(v);
        }
    } else if (group == QLatin1String("density")) {
        result = asPx(densityObject().value(name));
    } else if (group == QLatin1String("focus") || group == QLatin1String("selection")
               || group == QLatin1String("icons")) {
        const QJsonValue v = tokens_.value(group).toObject().value(name);
        result = v.isDouble() ? asPx(v) : asColorRef(v);
    } else if (group == QLatin1String("font") && name == QLatin1String("family")) {
        const QString family = tokens_.value(QStringLiteral("typography")).toObject()
                                      .value(QStringLiteral("family")).toString();
        if (!family.isEmpty()) result = ResolvedToken{QLatin1Char('"') + family + QLatin1Char('"'), std::nullopt};
    } else if (group == QLatin1String("type")) {
        const QString style = name.section(QLatin1Char('.'), 0, 0);
        const QString field = name.section(QLatin1Char('.'), 1);
        const QJsonArray spec = tokens_.value(QStringLiteral("typography")).toObject()
                                       .value(QStringLiteral("styles")).toObject()
                                       .value(style).toArray();
        if (spec.size() >= 3) {
            if (field == QLatin1String("size"))
                result = asPx(spec.at(0));
            else if (field == QLatin1String("lineHeight"))
                result = asPx(spec.at(1));
            else if (field == QLatin1String("weight"))
                if (const int w = weightValue(spec.at(2).toString()))
                    result = ResolvedToken{QString::number(w), std::nullopt};
        }
    }

    if (!result) return std::nullopt;

    if (!state.isEmpty()) {
        // A state layer only makes sense on a color.
        const QJsonValue o = tokens_.value(QStringLiteral("stateLayer")).toObject()
                                    .value(state + QStringLiteral("Opacity"));
        if (!result->color || !o.isDouble()) return std::nullopt;
        result->color->setAlphaF(o.toDouble());
    }
    if (result->color) result->text = cssColor(*result->color);
    return result;
}

QString Theme::styleSheet(QStringList* unresolved) const
{
    static const QRegularExpression placeholder(
        QStringLiteral(R"(\{\{\s*([A-Za-z0-9_.\-|]+)\s*\}\})"));

    QString out;
    out.reserve(template_.size());
    int last = 0;
    auto it = placeholder.globalMatch(template_);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        out += QStringView(template_).mid(last, m.capturedStart() - last);
        const QString key = m.captured(1);
        if (const auto r = resolve(key)) {
            out += r->text;
        } else {
            out += m.captured(0);
            if (unresolved && !unresolved->contains(key)) unresolved->append(key);
        }
        last = m.capturedEnd();
    }
    out += QStringView(template_).mid(last);
    return out;
}

QPalette Theme::palette() const
{
    QPalette p;
    auto set = [&](QPalette::ColorGroup g, QPalette::ColorRole r, const QColor& c) {
        if (c.isValid()) p.setColor(g, r, c);
    };
    auto all = [&](QPalette::ColorRole r, const QString& role) {
        set(QPalette::All, r, color(role));
    };
    auto withOpacity = [&](const QString& role, const QString& opacityName) {
        QColor c = color(role);
        c.setAlphaF(opacity(opacityName));
        return c;
    };
    const QJsonObject selection = tokens_.value(QStringLiteral("selection")).toObject();
    const QString selectionFill = selection.value(QStringLiteral("fill")).toString();
    const QString unfocusedFill = selection.value(QStringLiteral("unfocusedFill")).toString();
    const QString focusColor = tokens_.value(QStringLiteral("focus")).toObject()
                                      .value(QStringLiteral("ringColor")).toString();

    all(QPalette::Window,          QStringLiteral("surface"));
    all(QPalette::WindowText,      QStringLiteral("on-surface"));
    all(QPalette::Base,            QStringLiteral("surface"));
    all(QPalette::AlternateBase,   QStringLiteral("surface-container"));
    all(QPalette::Text,            QStringLiteral("on-surface"));
    all(QPalette::Button,          QStringLiteral("surface-container-high"));
    all(QPalette::ButtonText,      QStringLiteral("on-surface"));
    all(QPalette::BrightText,      QStringLiteral("inverse-on-surface"));
    all(QPalette::PlaceholderText, QStringLiteral("on-surface-variant"));
    all(QPalette::ToolTipBase,     QStringLiteral("inverse-surface"));
    all(QPalette::ToolTipText,     QStringLiteral("inverse-on-surface"));
    all(QPalette::Link,            QStringLiteral("primary"));
    all(QPalette::LinkVisited,     QStringLiteral("primary"));
    all(QPalette::Highlight,       selectionFill);
    all(QPalette::HighlightedText, QStringLiteral("on-primary-container"));
    // Fusion draws bevels and frames from these.
    all(QPalette::Light,           QStringLiteral("surface"));
    all(QPalette::Midlight,        QStringLiteral("surface-container"));
    all(QPalette::Mid,             QStringLiteral("outline-variant"));
    all(QPalette::Dark,            QStringLiteral("outline"));
    all(QPalette::Shadow,          QStringLiteral("scrim"));
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    all(QPalette::Accent,          focusColor);
#endif

    // Selection in a window that does not have focus.
    set(QPalette::Inactive, QPalette::Highlight, color(unfocusedFill));
    set(QPalette::Inactive, QPalette::HighlightedText, color(QStringLiteral("on-surface")));

    // Disabled content and containers use the state-layer opacities.
    const QColor disabledContent =
        withOpacity(QStringLiteral("on-surface"), QStringLiteral("disabledContentOpacity"));
    const QColor disabledContainer =
        withOpacity(QStringLiteral("on-surface"), QStringLiteral("disabledContainerOpacity"));
    for (auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText,
                      QPalette::HighlightedText, QPalette::PlaceholderText})
        set(QPalette::Disabled, role, disabledContent);
    set(QPalette::Disabled, QPalette::Highlight, disabledContainer);

    Q_UNUSED(focusColor)
    return p;
}

// ---------------------------------------------------------------------------
// Fonts and application
// ---------------------------------------------------------------------------

bool Theme::registerFonts()
{
    static bool registered = false;
    const QString family = tokens_.value(QStringLiteral("typography")).toObject()
                                  .value(QStringLiteral("family")).toString();
    if (!registered) {
        registered = true;
        const QDir dir(QStringLiteral(":/theme/fonts"));
        for (const QString& file : dir.entryList({QStringLiteral("*.ttf"), QStringLiteral("*.otf")})) {
            if (QFontDatabase::addApplicationFont(dir.filePath(file)) < 0)
                qWarning() << "Theme: could not load font" << file;
        }
    }
    const bool available = QFontDatabase::families().contains(family, Qt::CaseInsensitive);
    if (!available)
        qWarning().noquote() << "Theme: font family" << family
                             << "is not available; Qt will substitute a system font";
    return available;
}

void Theme::apply(QApplication& app)
{
    if (!loaded_) {
        qWarning() << "Theme: apply() called before tokens were loaded";
        return;
    }

    if (!styleApplied_) {
        // Fusion draws every control from the palette on every platform,
        // so Light/Dark look the same on Linux, macOS and Windows.
        if (QStyle* fusion = QStyleFactory::create(QStringLiteral("Fusion")))
            app.setStyle(fusion);
        registerFonts();
        styleApplied_ = true;
    }

    app.setPalette(palette());
    app.setFont(font(QStringLiteral("Body")));

    QStringList unresolved;
    app.setStyleSheet(styleSheet(&unresolved));
    if (!unresolved.isEmpty())
        qWarning().noquote() << "Theme: unresolved stylesheet tokens:" << unresolved.join(QStringLiteral(", "));
}
