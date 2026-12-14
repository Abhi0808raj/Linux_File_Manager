#include "gui/settings/settings_ui.hpp"
#include "gui/settings_page.hpp"

#include <QCoreApplication>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

QWidget* SettingsPanels::about(SettingsPage* page)
{
    const auto panel = SettingsUi::makePanel(
        QObject::tr("About"),
        QObject::tr("File Manager · Version %1").arg(QCoreApplication::applicationVersion()));

    SettingsUi::addNote(panel.layout,
                        QObject::tr("Native title bars and window controls follow Linux, Windows "
                                    "and macOS conventions. Shortcuts shown here use Linux/Windows "
                                    "notation."));

    auto* shortcuts = SettingsUi::makeButton(QObject::tr("Keyboard shortcuts…"), "text");
    auto* row = new QHBoxLayout;
    row->addWidget(shortcuts);
    row->addStretch();
    panel.layout->addLayout(row);
    QObject::connect(shortcuts, &QPushButton::clicked, page, [page] {
        page->showCategory(SettingsPage::Category::KeyboardAndAccessibility);
    });

    return panel.widget;
}
