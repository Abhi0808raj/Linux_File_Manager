#include "gui/settings/settings_ui.hpp"

#include <QHBoxLayout>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QWidget>

#include "gui/settings_controls.hpp"
#include "gui/settings_page.hpp"
#include "gui/theme.hpp"

QWidget* SettingsPanels::appearance(SettingsPage* page)
{
    using namespace SettingsUi;
    const Theme& theme = Theme::instance();

    Panel panel = makePanel(QObject::tr("Appearance"));
    QVBoxLayout* layout = panel.layout;

    SelectBox* themeSelect = addSelectRow(
        layout, QObject::tr("Theme"), QObject::tr("Follow your desktop or choose a theme."),
        {QObject::tr("Light"), QObject::tr("Dark"), QObject::tr("System")}, 2);
    addSelectRow(layout, QObject::tr("Density"),
                 QObject::tr("Choose the spacing of file rows and navigation."),
                 {QObject::tr("Comfortable"), QObject::tr("Compact")}, 0);
    addSelectRow(layout, QObject::tr("Icon size"), QObject::tr("Applies to the grid view."),
                 {QObject::tr("Small · 48 px"), QObject::tr("Medium · 64 px"),
                  QObject::tr("Large · 96 px")},
                 1);
    addSwitchRow(layout, QObject::tr("Show preview pane"),
                 QObject::tr("Show a preview beside the file list."), true);
    addSwitchRow(layout, QObject::tr("Show status bar"),
                 QObject::tr("Show item count, selection size and available space."), true);

    // Own container so these radios are exclusive only among themselves.
    auto* choices = new QWidget;
    auto* choicesRow = new QHBoxLayout(choices);
    choicesRow->setContentsMargins(0, 0, 0, 0);
    choicesRow->setSpacing(theme.space(16));
    QList<RadioOption*> radios;
    for (const QString& name : {QObject::tr("Light"), QObject::tr("Dark"), QObject::tr("System")}) {
        auto* radio = new RadioOption(name, choices);
        radios.append(radio);
        choicesRow->addWidget(radio);
    }
    choicesRow->addStretch();
    layout->addWidget(choices);
    radios[2]->setChecked(true);

    for (int i = 0; i < radios.size(); ++i) {
        QObject::connect(radios[i], &QAbstractButton::toggled, themeSelect, [=](bool on) {
            if (on) {
                QSignalBlocker block(themeSelect);
                themeSelect->setCurrentIndex(i);
            }
        });
    }
    QObject::connect(themeSelect, &QComboBox::currentIndexChanged, choices, [radios](int i) {
        if (i >= 0 && i < radios.size())
            radios[i]->setChecked(true);
    });

    auto* actions = new QHBoxLayout;
    QPushButton* reset = makeButton(QObject::tr("Reset layout"), QStringLiteral("outlined"));
    QObject::connect(reset, &QPushButton::clicked, page,
                     [page] { page->requestComingSoon(QObject::tr("Reset layout")); });
    actions->addWidget(reset);
    actions->addStretch();
    layout->addLayout(actions);

    addResetButton(layout, page);
    return panel.widget;
}
