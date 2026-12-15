// tests/unit/test_file_view_menus.cpp
//
// FileView additions for workspace v3: the empty-space menu (Sort By, View
// Mode, Show Hidden Files, "coming soon" items) and hidden files on by
// default. Creating files is covered by test_file_creation (core).

#include <gtest/gtest.h>

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QFileSystemModel>
#include <QHeaderView>
#include <QListView>
#include <QMenu>
#include <QSignalSpy>
#include <QTableView>

#include "gui/file_view.hpp"

namespace {

class FileViewMenusTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        if (!QCoreApplication::instance()) {
            static int   argc   = 0;
            static char* argv[] = { nullptr };
            new QApplication(argc, argv);
        }
    }

    // Visible texts of a menu, separators skipped.
    static QStringList texts(const QMenu* menu) {
        QStringList out;
        for (const QAction* a : menu->actions())
            if (!a->isSeparator()) out << a->text();
        return out;
    }

    static QAction* find(const QMenu* menu, const QString& text) {
        for (QAction* a : menu->actions())
            if (a->text() == text) return a;
        return nullptr;
    }
};

} // namespace

// --- Hidden files -----------------------------------------------------------

TEST_F(FileViewMenusTest, HiddenFilesAreShownByDefault) {
    FileView view;
    EXPECT_TRUE(view.showHiddenFiles());
    ASSERT_NE(view.showHiddenAction(), nullptr);
    EXPECT_TRUE(view.showHiddenAction()->isCheckable());
    EXPECT_TRUE(view.showHiddenAction()->isChecked());
    EXPECT_FALSE(view.showHiddenAction()->shortcut().isEmpty());
}

TEST_F(FileViewMenusTest, ShowHiddenFilesTogglesTheModelFilter) {
    FileView view;
    auto* model = view.findChild<QFileSystemModel*>();
    ASSERT_NE(model, nullptr);
    QSignalSpy spy(&view, &FileView::showHiddenFilesChanged);

    view.setShowHiddenFiles(false);
    EXPECT_FALSE(model->filter().testFlag(QDir::Hidden));
    EXPECT_FALSE(view.showHiddenAction()->isChecked());
    ASSERT_EQ(spy.count(), 1);
    EXPECT_FALSE(spy.at(0).at(0).toBool());

    view.setShowHiddenFiles(false);  // unchanged: no signal
    EXPECT_EQ(spy.count(), 1);

    view.showHiddenAction()->trigger();  // the menu item turns it back on
    EXPECT_TRUE(model->filter().testFlag(QDir::Hidden));
    EXPECT_TRUE(view.showHiddenFiles());
    ASSERT_EQ(spy.count(), 2);
    EXPECT_TRUE(spy.at(1).at(0).toBool());
}

// --- Empty-space menu -------------------------------------------------------

TEST_F(FileViewMenusTest, BackgroundMenuMatchesTheDesign) {
    FileView view;
    ASSERT_NE(view.backgroundMenu(), nullptr);
    EXPECT_EQ(texts(view.backgroundMenu()),
              QStringList({"New Folder", "Paste", "Sort By", "View Mode", "Show Hidden Files",
                           "Preview Pane", "Open Terminal Here", "Properties"}));

    QAction* sortBy = find(view.backgroundMenu(), "Sort By");
    ASSERT_NE(sortBy, nullptr);
    ASSERT_NE(sortBy->menu(), nullptr);
    EXPECT_EQ(texts(sortBy->menu()),
              QStringList({"Name", "Kind", "Date Modified", "Size", "Ascending", "Descending"}));

    QAction* viewMode = find(view.backgroundMenu(), "View Mode");
    ASSERT_NE(viewMode, nullptr);
    ASSERT_NE(viewMode->menu(), nullptr);
    EXPECT_EQ(texts(viewMode->menu()), QStringList({"List", "Grid"}));
}

TEST_F(FileViewMenusTest, ItemMenuIsUnchanged) {
    FileView view;
    EXPECT_EQ(texts(view.itemMenu()),
              QStringList({"Open", "Open With...", "Copy", "Cut", "Paste", "Rename", "Delete",
                           "New Folder", "Properties"}));
}

TEST_F(FileViewMenusTest, UnbuiltFeaturesAskForTheComingSoonScreen) {
    FileView view;
    QSignalSpy spy(&view, &FileView::comingSoonRequested);

    find(view.backgroundMenu(), "Open Terminal Here")->trigger();

    ASSERT_EQ(spy.count(), 1);
    EXPECT_EQ(spy.at(0).at(0).toString(), "Terminal integration");
}

TEST_F(FileViewMenusTest, PreviewPaneIsACheckableToggle) {
    FileView view;
    QSignalSpy comingSoon(&view, &FileView::comingSoonRequested);
    QAction* preview = find(view.backgroundMenu(), "Preview Pane");
    ASSERT_EQ(preview, view.previewPaneAction());
    QSignalSpy triggered(preview, &QAction::triggered);

    EXPECT_TRUE(preview->isCheckable());
    EXPECT_FALSE(preview->isChecked());
    preview->trigger();

    ASSERT_EQ(triggered.count(), 1);
    EXPECT_TRUE(triggered.at(0).at(0).toBool());
    EXPECT_EQ(comingSoon.count(), 0);
}

TEST_F(FileViewMenusTest, ViewModeMenuSwitchesBetweenListAndGrid) {
    FileView view;
    QSignalSpy spy(&view, &FileView::viewModeChanged);
    QMenu* viewMode = find(view.backgroundMenu(), "View Mode")->menu();

    find(viewMode, "Grid")->trigger();
    EXPECT_EQ(view.currentViewMode(), ViewMode::Grid);
    emit view.backgroundMenu()->aboutToShow();
    EXPECT_TRUE(find(viewMode, "Grid")->isChecked());
    EXPECT_FALSE(find(viewMode, "List")->isChecked());

    find(viewMode, "List")->trigger();
    EXPECT_EQ(view.currentViewMode(), ViewMode::Table);
    ASSERT_EQ(spy.count(), 2);
    EXPECT_EQ(spy.at(0).at(0).value<ViewMode>(), ViewMode::Grid);
    EXPECT_EQ(spy.at(1).at(0).value<ViewMode>(), ViewMode::Table);
}

// The grid shares the table's selection, so the status line and file
// actions see what was picked in either view.
TEST_F(FileViewMenusTest, GridSharesTheTableSelection) {
    FileView view;
    auto* table = view.findChild<QTableView*>();
    auto* grid = view.findChild<QListView*>(QStringLiteral("fileGrid"));
    ASSERT_NE(table, nullptr);
    ASSERT_NE(grid, nullptr);
    EXPECT_EQ(grid->viewMode(), QListView::IconMode);
    EXPECT_EQ(grid->selectionModel(), table->selectionModel());
    EXPECT_EQ(grid->selectionBehavior(), QAbstractItemView::SelectRows);
}

TEST_F(FileViewMenusTest, GridIconSizeDefaultsToMediumAndCanChange) {
    FileView view;
    auto* grid = view.findChild<QListView*>(QStringLiteral("fileGrid"));
    ASSERT_NE(grid, nullptr);
    EXPECT_EQ(grid->iconSize(), QSize(64, 64));
    view.setGridIconSize(96);
    EXPECT_EQ(grid->iconSize(), QSize(96, 96));
}

TEST_F(FileViewMenusTest, SortByMenuSortsTheTable) {
    FileView view;
    auto* table = view.findChild<QTableView*>();
    ASSERT_NE(table, nullptr);
    QMenu* sortMenu = find(view.backgroundMenu(), "Sort By")->menu();

    emit view.backgroundMenu()->aboutToShow();
    EXPECT_TRUE(find(sortMenu, "Name")->isChecked());
    EXPECT_TRUE(find(sortMenu, "Ascending")->isChecked());

    find(sortMenu, "Size")->trigger();
    find(sortMenu, "Descending")->trigger();
    EXPECT_EQ(table->horizontalHeader()->sortIndicatorSection(), 1);  // logical Size
    EXPECT_EQ(table->horizontalHeader()->sortIndicatorOrder(), Qt::DescendingOrder);

    // Sorting from a column header shows up in the menu next time.
    table->sortByColumn(3, Qt::AscendingOrder);
    emit view.backgroundMenu()->aboutToShow();
    EXPECT_TRUE(find(sortMenu, "Date Modified")->isChecked());
    EXPECT_TRUE(find(sortMenu, "Ascending")->isChecked());
}

// Name takes the spare width so Size sits against the right edge.
TEST_F(FileViewMenusTest, NameColumnStretches) {
    FileView view;
    auto* table = view.findChild<QTableView*>();
    ASSERT_NE(table, nullptr);
    QHeaderView* header = table->horizontalHeader();
    EXPECT_FALSE(header->stretchLastSection());
    EXPECT_EQ(header->sectionResizeMode(0), QHeaderView::Stretch);
}
