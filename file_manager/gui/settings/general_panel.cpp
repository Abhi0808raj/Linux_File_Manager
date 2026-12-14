#include "gui/settings/settings_ui.hpp"

#include <QObject>
#include <QWidget>

QWidget* SettingsPanels::general(SettingsPage* page)
{
    auto panel = SettingsUi::makePanel(QObject::tr("General"));

    SettingsUi::addSelectRow(panel.layout, QObject::tr("Startup location"),
                             QObject::tr("Choose the folder shown when a new window opens."),
                             {QObject::tr("Home"), QObject::tr("Desktop"),
                              QObject::tr("Documents"), QObject::tr("Last visited folder")},
                             0);
    SettingsUi::addSwitchRow(panel.layout, QObject::tr("Restore previous tabs"),
                             QObject::tr("Reopen your last workspace when the application starts."),
                             true);
    SettingsUi::addSelectRow(panel.layout, QObject::tr("Open files and folders"),
                             QObject::tr("Choose how pointer activation opens an item."),
                             {QObject::tr("Double-click"), QObject::tr("Single-click")}, 0);
    SettingsUi::addSelectRow(panel.layout, QObject::tr("New tab location"),
                             QObject::tr("Choose the starting folder for a new tab."),
                             {QObject::tr("Current folder"), QObject::tr("Home"),
                              QObject::tr("Startup location")},
                             0);
    SettingsUi::addResetButton(panel.layout, page);

    return panel.widget;
}
