#include "gui/settings/settings_ui.hpp"

#include <QObject>
#include <QWidget>

QWidget* SettingsPanels::previews(SettingsPage* page)
{
    auto panel = SettingsUi::makePanel(QObject::tr("Previews"));

    SettingsUi::addSelectRow(panel.layout, QObject::tr("Generate thumbnails"),
                             QObject::tr("Limit thumbnails to local storage by default."),
                             {QObject::tr("Local files only"), QObject::tr("All files"),
                              QObject::tr("Never")},
                             0);
    SettingsUi::addSelectRow(panel.layout, QObject::tr("Thumbnail size limit"),
                             QObject::tr("Skip thumbnails for files larger than this limit."),
                             {QObject::tr("5 MB"), QObject::tr("20 MB"), QObject::tr("100 MB"),
                              QObject::tr("No limit")},
                             1);
    SettingsUi::addSwitchRow(panel.layout, QObject::tr("Preview on selection"),
                             QObject::tr("Update the preview when one item is selected."), true);
    SettingsUi::addSelectRow(panel.layout, QObject::tr("Executable text files"),
                             QObject::tr("Preview the content; never execute on selection."),
                             {QObject::tr("Show as text"), QObject::tr("Don't preview")}, 0);
    SettingsUi::addResetButton(panel.layout, page);

    return panel.widget;
}
