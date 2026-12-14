#include "gui/settings/settings_ui.hpp"

#include <QObject>
#include <QVBoxLayout>
#include <QWidget>

QWidget* SettingsPanels::fileOperations(SettingsPage* page)
{
    auto panel = SettingsUi::makePanel(QObject::tr("File operations"));

    SettingsUi::addSelectRow(panel.layout, QObject::tr("Delete key behavior"),
                             QObject::tr("Keep recoverable files in Trash."),
                             {QObject::tr("Move to Trash"), QObject::tr("Delete permanently")}, 0);
    SettingsUi::addSwitchRow(panel.layout, QObject::tr("Confirm permanent deletion"),
                             QObject::tr("Always explain when a file cannot be restored."), true);
    SettingsUi::addSelectRow(panel.layout, QObject::tr("Name conflicts"),
                             QObject::tr("Choose a resolution before replacing an existing file."),
                             {QObject::tr("Ask every time"), QObject::tr("Keep both"),
                              QObject::tr("Replace"), QObject::tr("Skip")},
                             0);
    SettingsUi::addSwitchRow(panel.layout, QObject::tr("Show completed operations"),
                             QObject::tr("Keep recent results available in the operations panel."),
                             true);
    SettingsUi::addResetButton(panel.layout, page);

    return panel.widget;
}
