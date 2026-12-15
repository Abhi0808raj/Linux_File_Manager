#include "gui/settings/settings_ui.hpp"

#include <QObject>
#include <QWidget>

#include "controllers/workspace_system.hpp"
#include "gui/settings_controls.hpp"

QWidget* SettingsPanels::general(SettingsPage* page)
{
    auto panel = SettingsUi::makePanel(QObject::tr("General"));

    // Options in StartupLocation order.
    SelectBox* startup = SettingsUi::addSelectRow(
        panel.layout, QObject::tr("Startup location"),
        QObject::tr("Choose the folder shown when a new window opens."),
        {QObject::tr("Home"), QObject::tr("Desktop"),
         QObject::tr("Documents"), QObject::tr("Last visited folder")},
        static_cast<int>(WorkspaceSystem::startupLocation()));
    QObject::connect(startup, &QComboBox::currentIndexChanged, startup, [](int index) {
        if (index >= 0)
            WorkspaceSystem::setStartupLocation(static_cast<WorkspaceSystem::StartupLocation>(index));
    });
    SettingSwitch* restoreTabs = SettingsUi::addSwitchRow(
        panel.layout, QObject::tr("Restore previous tabs"),
        QObject::tr("Reopen your last workspace when the application starts."),
        WorkspaceSystem::restoreTabs());
    QObject::connect(restoreTabs, &QAbstractButton::toggled, restoreTabs, &WorkspaceSystem::setRestoreTabs);
    // Options in ItemActivation order.
    SelectBox* activation = SettingsUi::addSelectRow(
        panel.layout, QObject::tr("Open files and folders"),
        QObject::tr("Choose how pointer activation opens an item."),
        {QObject::tr("Double-click"), QObject::tr("Single-click")},
        static_cast<int>(WorkspaceSystem::itemActivation()));
    QObject::connect(activation, &QComboBox::currentIndexChanged, activation, [](int index) {
        if (index >= 0)
            WorkspaceSystem::setItemActivation(static_cast<WorkspaceSystem::ItemActivation>(index));
    });
    // Options in NewTabLocation order.
    SelectBox* newTab = SettingsUi::addSelectRow(
        panel.layout, QObject::tr("New tab location"),
        QObject::tr("Choose the starting folder for a new tab."),
        {QObject::tr("Current folder"), QObject::tr("Home"), QObject::tr("Startup location")},
        static_cast<int>(WorkspaceSystem::newTabLocation()));
    QObject::connect(newTab, &QComboBox::currentIndexChanged, newTab, [](int index) {
        if (index >= 0)
            WorkspaceSystem::setNewTabLocation(static_cast<WorkspaceSystem::NewTabLocation>(index));
    });
    SettingsUi::addResetButton(panel.layout, page);

    return panel.widget;
}
