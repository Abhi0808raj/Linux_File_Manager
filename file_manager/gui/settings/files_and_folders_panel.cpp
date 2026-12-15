#include "gui/settings/settings_ui.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include "controllers/workspace_system.hpp"
#include "gui/settings_controls.hpp"
#include "gui/settings_page.hpp"
#include "gui/theme.hpp"

QWidget* SettingsPanels::filesAndFolders(SettingsPage* page)
{
    using namespace SettingsUi;
    Panel panel = makePanel(QObject::tr("Files & folders"));
    QVBoxLayout* layout = panel.layout;

    const int savedView = WorkspaceSystem::gridView() ? 1 : 0;
    SelectBox* view = addSelectRow(
        layout, QObject::tr("Default view"),
        QObject::tr("Use this view for folders without a saved preference."),
        {QObject::tr("Details list"), QObject::tr("Icons"), QObject::tr("Compact list")}, savedView);
    QObject::connect(view, &QComboBox::currentIndexChanged, view, [view, page](int i) {
        if (i == 0 || i == 1) {
            WorkspaceSystem::setGridView(i == 1);
            return;
        }
        // No compact view yet: show "coming soon" and put the saved choice back.
        const QSignalBlocker blocker(view);
        view->setCurrentIndex(WorkspaceSystem::gridView() ? 1 : 0);
        page->requestComingSoon(QObject::tr("Compact list"));
    });
    // In WorkspaceSystem::SortBy order.
    SelectBox* sort = addSelectRow(
        layout, QObject::tr("Sort by"),
        QObject::tr("Folders are grouped before files when enabled below."),
        {QObject::tr("Name · ascending"), QObject::tr("Name · descending"),
         QObject::tr("Size · ascending"), QObject::tr("Size · descending"),
         QObject::tr("Kind · ascending"), QObject::tr("Kind · descending"),
         QObject::tr("Modified · ascending"), QObject::tr("Modified · descending")},
        static_cast<int>(WorkspaceSystem::sortBy()));
    QObject::connect(sort, &QComboBox::currentIndexChanged, sort, [](int i) {
        if (i >= 0) WorkspaceSystem::setSortBy(static_cast<WorkspaceSystem::SortBy>(i));
    });
    SettingSwitch* foldersFirst = addSwitchRow(layout, QObject::tr("Folders first"),
                                               QObject::tr("Keep folders above files in sorted lists."),
                                               WorkspaceSystem::foldersFirst());
    QObject::connect(foldersFirst, &QAbstractButton::toggled, foldersFirst,
                     &WorkspaceSystem::setFoldersFirst);
    SettingSwitch* hidden = addSwitchRow(layout, QObject::tr("Show hidden files"),
                                         QObject::tr("Include files whose names begin with a dot."),
                                         WorkspaceSystem::showHiddenFiles());
    QObject::connect(hidden, &QAbstractButton::toggled, hidden, &WorkspaceSystem::setShowHiddenFiles);
    SettingSwitch* remember = addSwitchRow(
        layout, QObject::tr("Remember folder view"),
        QObject::tr("Save sorting and view mode separately for each folder."),
        WorkspaceSystem::rememberFolderView());
    QObject::connect(remember, &QAbstractButton::toggled, remember,
                     &WorkspaceSystem::setRememberFolderView);

    QVBoxLayout* card = addCard(layout, QObject::tr("Visible columns"));
    auto* columns = new QHBoxLayout;
    columns->setSpacing(Theme::instance().space(16));
    // By logical column; "Kind" as the file list's header calls it.
    const QString names[] = {QObject::tr("Name"), QObject::tr("Size"), QObject::tr("Kind"),
                             QObject::tr("Modified")};
    const workspace::Columns visible = WorkspaceSystem::visibleColumns();
    for (int column = 0; column < int(visible.size()); ++column) {
        auto* box = new SettingCheckBox(names[column]);
        box->setChecked(visible[column]);
        if (column == 0) {
            // Always visible: inert but painted normally, unlike setEnabled(false).
            box->setAttribute(Qt::WA_TransparentForMouseEvents);
            box->setFocusPolicy(Qt::NoFocus);
        } else {
            QObject::connect(box, &QAbstractButton::toggled, box,
                             [column](bool on) { WorkspaceSystem::setColumnVisible(column, on); });
        }
        columns->addWidget(box);
    }
    columns->addStretch();
    card->addLayout(columns);
    addNote(card, QObject::tr("Drag column headers in the file list to reorder them. "
                              "Name always remains visible."));

    addResetButton(layout, page);
    return panel.widget;
}
