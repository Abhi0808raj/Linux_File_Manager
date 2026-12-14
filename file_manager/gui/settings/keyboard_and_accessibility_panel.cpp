#include "gui/settings/settings_ui.hpp"

#include "gui/theme.hpp"
#include "gui/workspace_layout.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QObject>
#include <QVBoxLayout>
#include <QWidget>

namespace {

void addShortcutRow(QVBoxLayout* card, const QString& action, const QString& keys)
{
    auto* row = new QHBoxLayout;
    row->setSpacing(Theme::instance().space(16));

    auto* name = new QLabel(action);
    name->setProperty("textStyle", "body");
    name->setFixedWidth(WorkspaceLayout::kShortcutNameWidth);
    row->addWidget(name);

    auto* value = new QLabel(keys);
    value->setProperty("textStyle", "value");
    row->addWidget(value);
    row->addStretch();

    card->addLayout(row);
}

} // namespace

QWidget* SettingsPanels::keyboardAndAccessibility(SettingsPage* page)
{
    auto panel = SettingsUi::makePanel(QObject::tr("Keyboard & accessibility"));
    auto* layout = panel.layout;

    SettingsUi::addSelectRow(layout, QObject::tr("Text size"),
                             QObject::tr("Follow the desktop accessibility setting."),
                             {QObject::tr("System"), QObject::tr("Small"), QObject::tr("Medium"),
                              QObject::tr("Large")},
                             0);
    SettingsUi::addSelectRow(layout, QObject::tr("Reduced motion"),
                             QObject::tr("Use the operating system preference."),
                             {QObject::tr("System"), QObject::tr("On"), QObject::tr("Off")}, 0);
    SettingsUi::addSwitchRow(layout, QObject::tr("Focus indication"),
                             QObject::tr("Keep a visible outline for keyboard navigation."), true);

    auto* card = SettingsUi::addCard(layout, QObject::tr("Keyboard shortcuts"));
    addShortcutRow(card, QObject::tr("New folder"), QObject::tr("Ctrl+Shift+N"));
    addShortcutRow(card, QObject::tr("Rename"), QObject::tr("F2"));
    addShortcutRow(card, QObject::tr("Search / location"), QObject::tr("Ctrl+F / Ctrl+L"));
    addShortcutRow(card, QObject::tr("New tab / close tab"), QObject::tr("Ctrl+T / Ctrl+W"));
    addShortcutRow(card, QObject::tr("Open context menu"), QObject::tr("Shift+F10"));
    addShortcutRow(card, QObject::tr("Move to Trash"), QObject::tr("Delete"));
    addShortcutRow(card, QObject::tr("Select all / copy / paste"),
                   QObject::tr("Ctrl+A / Ctrl+C / Ctrl+V"));

    auto* note = new QLabel(QObject::tr(
        "On macOS, standard editing shortcuts use Command. Keep native platform conventions."));
    note->setProperty("textStyle", "caption");
    note->setWordWrap(true);
    card->addWidget(note);

    SettingsUi::addResetButton(layout, page);
    return panel.widget;
}
