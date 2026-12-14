#include "gui/settings/settings_ui.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QVBoxLayout>

#include "gui/settings_controls.hpp"
#include "gui/settings_page.hpp"
#include "gui/theme.hpp"
#include "gui/workspace_layout.hpp"

namespace {

// FM / Setting row (Figma 21:832): label and description on the left, the
// control on the trailing edge; 16 px side and 12 px vertical padding,
// 24 px gap. A row with a switch toggles it when clicked anywhere.
class SettingRow : public QWidget {
public:
    SettingRow(const QString& label, const QString& description, QWidget* control)
    {
        const Theme& theme = Theme::instance();
        auto* layout = new QHBoxLayout(this);
        layout->setContentsMargins(theme.space(16), theme.space(12), theme.space(16), theme.space(12));
        layout->setSpacing(theme.space(24));

        auto* text = new QVBoxLayout;
        text->setSpacing(theme.space(4));
        auto* title = new QLabel(label, this);
        title->setProperty("textStyle", QStringLiteral("label"));
        title->setWordWrap(true);
        text->addWidget(title);
        auto* body = new QLabel(description, this);
        body->setProperty("textStyle", QStringLiteral("body"));
        body->setWordWrap(true);
        text->addWidget(body);
        layout->addLayout(text, 1);
        layout->addWidget(control, 0, Qt::AlignVCenter);

        control->setAccessibleName(label);
        control->setAccessibleDescription(description);
        toggle_ = qobject_cast<SettingSwitch*>(control);
        if (toggle_) setCursor(Qt::PointingHandCursor);
    }

protected:
    void mouseReleaseEvent(QMouseEvent* event) override
    {
        if (toggle_ && event->button() == Qt::LeftButton && rect().contains(event->position().toPoint()))
            toggle_->click();
        QWidget::mouseReleaseEvent(event);
    }

private:
    SettingSwitch* toggle_ = nullptr;
};

void addDivider(QVBoxLayout* layout)
{
    auto* line = new QFrame;
    line->setProperty("role", QStringLiteral("separator"));
    line->setFixedHeight(1);
    layout->addWidget(line);
}

QLabel* label(const QString& text, const char* style)
{
    auto* l = new QLabel(text);
    l->setProperty("textStyle", QString::fromLatin1(style));
    l->setWordWrap(true);
    return l;
}

} // namespace

namespace SettingsUi {

QString defaultNote()
{
    return QObject::tr("Changes apply immediately and are saved automatically.");
}

Panel makePanel(const QString& title, const QString& note)
{
    Panel panel;
    panel.widget = new QWidget;
    panel.widget->setMaximumWidth(WorkspaceLayout::kSettingsContentWidth);
    panel.layout = new QVBoxLayout(panel.widget);
    panel.layout->setContentsMargins(0, 0, 0, 0);
    panel.layout->setSpacing(Theme::instance().space(16));
    QLabel* headline = label(title, "headline");
    headline->setAccessibleName(title);
    panel.layout->addWidget(headline);
    if (!note.isEmpty()) panel.layout->addWidget(label(note, "body"));
    return panel;
}

SettingSwitch* addSwitchRow(QVBoxLayout* layout, const QString& text,
                            const QString& description, bool on)
{
    auto* toggle = new SettingSwitch;
    toggle->setChecked(on);
    layout->addWidget(new SettingRow(text, description, toggle));
    addDivider(layout);
    return toggle;
}

SelectBox* addSelectRow(QVBoxLayout* layout, const QString& text, const QString& description,
                        const QStringList& options, int current)
{
    auto* select = new SelectBox;
    select->addItems(options);
    select->setCurrentIndex(current);
    layout->addWidget(new SettingRow(text, description, select));
    addDivider(layout);
    return select;
}

QVBoxLayout* addCard(QVBoxLayout* layout, const QString& title, const QString& description)
{
    const Theme& theme = Theme::instance();
    auto* card = new QFrame;
    card->setProperty("role", QStringLiteral("card"));
    auto* inner = new QVBoxLayout(card);
    inner->setContentsMargins(theme.space(20), theme.space(20), theme.space(20), theme.space(20));
    inner->setSpacing(theme.space(12));
    QLabel* heading = label(title, "subtitle");
    inner->addWidget(heading);
    if (!description.isEmpty()) inner->addWidget(label(description, "body"));
    layout->addWidget(card);
    return inner;
}

QLabel* addNote(QVBoxLayout* layout, const QString& text)
{
    QLabel* note = label(text, "body");
    layout->addWidget(note);
    return note;
}

QPushButton* makeButton(const QString& text, const QString& variant, QWidget* parent)
{
    auto* button = new QPushButton(text, parent);
    if (!variant.isEmpty()) button->setProperty("variant", variant);
    button->setCursor(Qt::PointingHandCursor);
    button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    return button;
}

QLabel* makeBadge(const QString& text, QWidget* parent)
{
    auto* badge = new QLabel(text, parent);
    badge->setProperty("role", QStringLiteral("badge"));
    badge->setMinimumWidth(WorkspaceLayout::kBadgeWidth);
    // Exactly twice the stylesheet's space.16 radius; Qt draws square corners
    // when the radius exceeds half the height.
    badge->setFixedHeight(2 * Theme::instance().space(16));
    badge->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    return badge;
}

QPushButton* addResetButton(QVBoxLayout* layout, SettingsPage* page)
{
    QPushButton* reset = makeButton(QObject::tr("Reset this category…"), QStringLiteral("text"));
    reset->setObjectName(QStringLiteral("resetCategoryButton"));
    QObject::connect(reset, &QPushButton::clicked, page, &SettingsPage::confirmReset);
    layout->addWidget(reset, 0, Qt::AlignLeft);
    return reset;
}

} // namespace SettingsUi
