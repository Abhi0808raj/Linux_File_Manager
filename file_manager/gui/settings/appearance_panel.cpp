#include "gui/settings/settings_ui.hpp"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

#include "controllers/workspace_system.hpp"
#include "gui/settings_controls.hpp"
#include "gui/settings_page.hpp"
#include "gui/theme.hpp"

namespace {

// "Theme" box (Figma 137:2942): a Label heading over the Light / Dark /
// System radios, inside a 1 px outline-variant border.
void addThemeBox(QVBoxLayout* layout)
{
    Theme& theme = Theme::instance();
    auto* box = new QFrame;
    box->setProperty("role", QStringLiteral("optionGroup"));
    auto* inner = new QVBoxLayout(box);
    const int pad = theme.space(16);
    inner->setContentsMargins(pad, pad, pad, pad);
    inner->setSpacing(theme.space(12));

    auto* heading = new QLabel(QObject::tr("Theme"), box);
    heading->setProperty("textStyle", QStringLiteral("label"));
    inner->addWidget(heading);

    auto* row = new QHBoxLayout;
    row->setSpacing(theme.space(16));
    auto* group = new QButtonGroup(box);  // exclusive; ids are ModeChoice values
    const QString names[] = {QObject::tr("Light"), QObject::tr("Dark"), QObject::tr("System")};
    for (int i = 0; i < 3; ++i) {
        auto* radio = new RadioOption(names[i], box);
        radio->setCheckable(true);
        group->addButton(radio, i);
        row->addWidget(radio);
    }
    row->addStretch();
    inner->addLayout(row);
    layout->addWidget(box);

    group->button(static_cast<int>(theme.modeChoice()))->setChecked(true);
    QObject::connect(group, &QButtonGroup::idClicked, box, [&theme](int id) {
        theme.setModeChoice(static_cast<ModeChoice>(id));
    });
    // View › Theme can change it while this panel is open.
    QObject::connect(&theme, &Theme::changed, group, [group, &theme] {
        group->button(static_cast<int>(theme.modeChoice()))->setChecked(true);
    });
}

} // namespace

QWidget* SettingsPanels::appearance(SettingsPage* page)
{
    using namespace SettingsUi;
    Theme& theme = Theme::instance();

    Panel panel = makePanel(QObject::tr("Appearance"));
    QVBoxLayout* layout = panel.layout;

    addThemeBox(layout);

    // Options in Theme::Density order.
    SelectBox* density = addSelectRow(
        layout, QObject::tr("Density"), QObject::tr("Choose the spacing of file rows and navigation."),
        {QObject::tr("Comfortable"), QObject::tr("Compact")}, static_cast<int>(theme.density()));
    QObject::connect(density, &QComboBox::currentIndexChanged, density, [&theme](int i) {
        if (i >= 0) theme.setDensity(static_cast<Theme::Density>(i));
    });
    QObject::connect(&theme, &Theme::changed, density, [density, &theme] {
        density->setCurrentIndex(static_cast<int>(theme.density()));
    });

    // Options in WorkspaceSystem::IconSize order.
    SelectBox* iconSize = addSelectRow(
        layout, QObject::tr("Icon size"), QObject::tr("Applies to the grid view."),
        {QObject::tr("Small · 48 px"), QObject::tr("Medium · 64 px"), QObject::tr("Large · 96 px")},
        static_cast<int>(WorkspaceSystem::iconSize()));
    QObject::connect(iconSize, &QComboBox::currentIndexChanged, iconSize, [](int i) {
        if (i >= 0) WorkspaceSystem::setIconSize(static_cast<WorkspaceSystem::IconSize>(i));
    });

    SettingSwitch* preview = addSwitchRow(layout, QObject::tr("Show preview pane"),
                                          QObject::tr("Show a preview beside the file list."),
                                          WorkspaceSystem::showPreviewPane());
    QObject::connect(preview, &QAbstractButton::toggled, preview, &WorkspaceSystem::setShowPreviewPane);

    SettingSwitch* statusBar = addSwitchRow(
        layout, QObject::tr("Show status bar"),
        QObject::tr("Show item count, selection size and available space."),
        WorkspaceSystem::showStatusBar());
    QObject::connect(statusBar, &QAbstractButton::toggled, statusBar, &WorkspaceSystem::setShowStatusBar);

    // Resets everything on this page, the same as "Reset this category…".
    auto* actions = new QHBoxLayout;
    QPushButton* reset = makeButton(QObject::tr("Reset layout"), QStringLiteral("outlined"));
    QObject::connect(reset, &QPushButton::clicked, page, &SettingsPage::confirmReset);
    actions->addWidget(reset);
    actions->addStretch();
    layout->addLayout(actions);

    addResetButton(layout, page);
    return panel.widget;
}
