#include "gui/settings/settings_ui.hpp"

#include "gui/settings_page.hpp"
#include "gui/theme.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

QPushButton* addPluginButton(QHBoxLayout* row, SettingsPage* page, const QString& text,
                             const QString& variant)
{
    auto* button = SettingsUi::makeButton(text, variant);
    button->setMinimumWidth(Theme::instance().space(48) * 2);
    QObject::connect(button, &QPushButton::clicked, page,
                     [page] { page->requestComingSoon(QObject::tr("Plugin management")); });
    row->addWidget(button, 0, Qt::AlignTop);
    return button;
}

void addPlugin(QVBoxLayout* layout, SettingsPage* page, const QString& title,
               const QString& description, const QString& badge,
               const QList<QPair<QString, QString>>& buttons)
{
    auto* card = SettingsUi::addCard(layout, title, description);
    auto* row  = new QHBoxLayout;
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(Theme::instance().space(12));
    row->addWidget(SettingsUi::makeBadge(badge), 0, Qt::AlignTop);
    for (const auto& [text, variant] : buttons)
        addPluginButton(row, page, text, variant);
    row->addStretch();
    card->addLayout(row);
}

} // namespace

QWidget* SettingsPanels::plugins(SettingsPage* page)
{
    auto panel = SettingsUi::makePanel(QObject::tr("Plugins"));

    auto* install = SettingsUi::makeButton(QObject::tr("Install from file…"), "outlined");
    QObject::connect(install, &QPushButton::clicked, page,
                     [page] { page->requestComingSoon(QObject::tr("Installing plugins")); });
    panel.layout->addWidget(install, 0, Qt::AlignLeft);

    // shortcut: placeholder plugins from the design, not the installed ones; list PluginManager's plugins when plugin management is built.
    addPlugin(panel.layout, page, QObject::tr("Quick checksum"),
              QObject::tr("Verify selected files with SHA-256."), QObject::tr("Enabled"),
              {{QObject::tr("Settings"), "outlined"}, {QObject::tr("Disable"), "text"}});
    addPlugin(panel.layout, page, QObject::tr("Archive tools"),
              QObject::tr("Compress and extract supported archives."), QObject::tr("Disabled"),
              {{QObject::tr("Enable"), "text"}, {QObject::tr("Remove"), "text"}});
    addPlugin(panel.layout, page, QObject::tr("Media preview"),
              QObject::tr("Requires a newer File Manager version."), QObject::tr("Needs update"),
              {{QObject::tr("Details"), "text"}});

    SettingsUi::addNote(panel.layout,
                        QObject::tr("Plugins run with your user permissions. Install only "
                                    "plugins from sources you trust."));
    SettingsUi::addResetButton(panel.layout, page);
    return panel.widget;
}
