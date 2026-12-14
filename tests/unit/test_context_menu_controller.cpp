// tests/unit/test_context_menu_controller.cpp
//
// ContextMenuController without the gui: a fake FileViewContext and a bare
// QTableView stand in for FileView, and the menu signals are only counted.

#include <gtest/gtest.h>

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QItemSelectionModel>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QTableView>
#include <QTemporaryDir>

#include "controllers/context_menu_controller.hpp"
#include "controllers/file_actions.hpp"
#include "controllers/file_view_context.hpp"
#include "core/context_menu_action_state.hpp"

namespace {

class FakeContext : public FileViewContext {
public:
    QString     path;
    QStringList selection;

    QString currentPath() const override { return path; }
    QStringList selectedPaths() const override { return selection; }
    void navigateTo(const QString& p) override { path = p; }
    void refresh() override {}
    void setCutPaths(const QStringList&) override {}
    void clearCutPaths() override {}
    bool showProperties(const QString&) override { return true; }
    QWidget* dialogParent() override { return nullptr; }
};

bool operator==(const ContextMenuActionState& a, const ContextMenuActionState& b)
{
    return a.open == b.open && a.openWith == b.openWith && a.copy == b.copy
        && a.cut == b.cut && a.paste == b.paste && a.rename == b.rename
        && a.del == b.del && a.newFolder == b.newFolder && a.properties == b.properties;
}

class ContextMenuControllerTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        if (!QCoreApplication::instance()) {
            static int   argc   = 0;
            static char* argv[] = { nullptr };
            new QApplication(argc, argv);
        }
    }

    void SetUp() override {
        for (const char* name : { "a.txt", "b.txt", "c.txt" })
            model_.appendRow(new QStandardItem(QString::fromLatin1(name)));
        view_.setModel(&model_);
        view_.setSelectionBehavior(QAbstractItemView::SelectRows);
        view_.setSelectionMode(QAbstractItemView::ExtendedSelection);
        view_.resize(400, 300);
    }

    QPoint rowCenter(int row) const { return view_.visualRect(model_.index(row, 0)).center(); }
    QItemSelectionModel* sel() const { return view_.selectionModel(); }
    void select(int row) {
        sel()->select(model_.index(row, 0), QItemSelectionModel::Select | QItemSelectionModel::Rows);
    }

    FakeContext           context_;
    FileActions           actions_{ context_ };
    ContextMenuController controller_{ context_, actions_ };
    QStandardItemModel    model_;
    QTableView            view_;
};

TEST_F(ContextMenuControllerTest, RightClickOnUnselectedRowSelectsOnlyItAndAsksForItemMenu) {
    select(0);
    QSignalSpy item(&controller_, &ContextMenuController::itemMenuRequested);
    QSignalSpy background(&controller_, &ContextMenuController::backgroundMenuRequested);
    int stateChanges = 0;
    QObject::connect(&controller_, &ContextMenuController::actionStateChanged,
                     [&](const ContextMenuActionState&) { ++stateChanges; });

    controller_.handleRequest(&view_, rowCenter(1));

    const QModelIndexList rows = sel()->selectedRows();
    ASSERT_EQ(rows.size(), 1);
    EXPECT_EQ(rows.first().row(), 1);
    EXPECT_EQ(stateChanges, 1);
    ASSERT_EQ(item.count(), 1);
    EXPECT_EQ(background.count(), 0);
    EXPECT_EQ(item.first().first().toPoint(), view_.viewport()->mapToGlobal(rowCenter(1)));
}

TEST_F(ContextMenuControllerTest, RightClickInsideMultiSelectionKeepsIt) {
    select(0);
    select(2);
    QSignalSpy item(&controller_, &ContextMenuController::itemMenuRequested);

    controller_.handleRequest(&view_, rowCenter(2));

    EXPECT_EQ(sel()->selectedRows().size(), 2);
    EXPECT_EQ(item.count(), 1);
}

TEST_F(ContextMenuControllerTest, RightClickOnEmptySpaceClearsSelectionAndAsksForBackgroundMenu) {
    select(0);
    const QPoint empty(10, view_.visualRect(model_.index(2, 0)).bottom() + 20);
    ASSERT_FALSE(view_.indexAt(empty).isValid());
    QSignalSpy item(&controller_, &ContextMenuController::itemMenuRequested);
    QSignalSpy background(&controller_, &ContextMenuController::backgroundMenuRequested);

    controller_.handleRequest(&view_, empty);

    EXPECT_TRUE(sel()->selectedRows().isEmpty());
    EXPECT_EQ(item.count(), 0);
    ASSERT_EQ(background.count(), 1);
    EXPECT_EQ(background.first().first().toPoint(), view_.viewport()->mapToGlobal(empty));
}

TEST_F(ContextMenuControllerTest, ActionStateMatchesComputeForWritableFolder) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const QString file = QDir(dir.path()).filePath("f.txt");
    QFile f(file);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    f.close();
    context_.path = dir.path();

    // Nothing selected, empty clipboard.
    EXPECT_TRUE(controller_.actionState() == ContextMenuActionState::compute(0, true, true, false));

    // One file selected, empty clipboard.
    context_.selection = { file };
    EXPECT_TRUE(controller_.actionState() == ContextMenuActionState::compute(1, true, true, true));

    // Copy fills the clipboard; then nothing selected.
    actions_.onCopy();
    context_.selection.clear();
    EXPECT_TRUE(controller_.actionState() == ContextMenuActionState::compute(0, true, false, false));
}

TEST_F(ContextMenuControllerTest, PrepareBackgroundMenuEnablesFolderPropertiesOnlyInAFolder) {
    QSignalSpy enabled(&controller_, &ContextMenuController::folderPropertiesEnabledChanged);

    controller_.prepareBackgroundMenu();
    context_.path = QDir::tempPath();
    controller_.prepareBackgroundMenu();

    ASSERT_EQ(enabled.count(), 2);
    EXPECT_FALSE(enabled.at(0).first().toBool());
    EXPECT_TRUE(enabled.at(1).first().toBool());
}

}  // namespace
