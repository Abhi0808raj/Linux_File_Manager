// tests/unit/test_workspace_widgets.cpp
//
// Workspace v3 widgets: ViewToggle, OperationStatus, ComingSoonPage and
// DropdownButton.

#include <gtest/gtest.h>

#include <QAction>
#include <QApplication>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QSignalSpy>
#include <QTest>
#include <QToolButton>

#include "gui/coming_soon_page.hpp"
#include "gui/dropdown_button.hpp"
#include "gui/operation_status.hpp"
#include "gui/theme.hpp"
#include "gui/view_toggle.hpp"

class WorkspaceWidgetsTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        if (!QCoreApplication::instance()) {
            static int   argc   = 0;
            static char* argv[] = { nullptr };
            new QApplication(argc, argv);
        }
    }
};

// --- ViewToggle -------------------------------------------------------------

TEST_F(WorkspaceWidgetsTest, ViewToggleStartsOnList) {
    ViewToggle toggle;
    EXPECT_EQ(toggle.view(), ViewToggle::View::List);
    EXPECT_TRUE(toggle.button(ViewToggle::View::List)->isChecked());
    EXPECT_FALSE(toggle.button(ViewToggle::View::Grid)->isChecked());
    EXPECT_EQ(toggle.button(ViewToggle::View::List)->objectName(), "listViewButton");
    EXPECT_EQ(toggle.button(ViewToggle::View::Grid)->objectName(), "gridViewButton");
}

// The owner decides whether a view exists: clicking Grid only asks for it.
TEST_F(WorkspaceWidgetsTest, ViewToggleClickRequestsViewWithoutSwitching) {
    ViewToggle toggle;
    QSignalSpy spy(&toggle, &ViewToggle::viewRequested);

    toggle.button(ViewToggle::View::Grid)->click();

    ASSERT_EQ(spy.count(), 1);
    EXPECT_EQ(spy.at(0).at(0).value<ViewToggle::View>(), ViewToggle::View::Grid);
    EXPECT_EQ(toggle.view(), ViewToggle::View::List);
    EXPECT_TRUE(toggle.button(ViewToggle::View::List)->isChecked());
    EXPECT_FALSE(toggle.button(ViewToggle::View::Grid)->isChecked());
}

TEST_F(WorkspaceWidgetsTest, ViewToggleSetViewChecksThatSegment) {
    ViewToggle toggle;
    toggle.setView(ViewToggle::View::Grid);
    EXPECT_EQ(toggle.view(), ViewToggle::View::Grid);
    EXPECT_TRUE(toggle.button(ViewToggle::View::Grid)->isChecked());
    EXPECT_FALSE(toggle.button(ViewToggle::View::List)->isChecked());
}

TEST_F(WorkspaceWidgetsTest, ViewToggleSegmentsAreControlHeightSquares) {
    ViewToggle toggle;
    const int size = Theme::instance().metrics().controlHeight;
    for (ViewToggle::View view : {ViewToggle::View::List, ViewToggle::View::Grid})
        EXPECT_EQ(toggle.button(view)->size(), QSize(size, size));
}

// --- OperationStatus --------------------------------------------------------

TEST_F(WorkspaceWidgetsTest, OperationStatusIsHiddenUntilUsed) {
    OperationStatus status;
    EXPECT_TRUE(status.isHidden());
    EXPECT_TRUE(status.text().isEmpty());
    EXPECT_FALSE(status.isError());
}

TEST_F(WorkspaceWidgetsTest, OperationStatusShowsProgress) {
    OperationStatus status;
    status.showProgress(QStringLiteral("Copying 3 items"), 150);

    EXPECT_FALSE(status.isHidden());
    EXPECT_EQ(status.text(), "Copying 3 items");
    EXPECT_FALSE(status.isError());
    auto* bar = status.findChild<QProgressBar*>(QStringLiteral("operationProgress"));
    ASSERT_NE(bar, nullptr);
    EXPECT_FALSE(bar->isHidden());
    EXPECT_EQ(bar->maximum(), 100);
    EXPECT_EQ(bar->value(), 100);  // clamped

    status.showProgress(QStringLiteral("Preparing"), -1);
    EXPECT_EQ(bar->minimum(), 0);
    EXPECT_EQ(bar->maximum(), 0);  // indeterminate
}

TEST_F(WorkspaceWidgetsTest, OperationStatusShowsErrorAndClears) {
    OperationStatus status;
    status.showError(QStringLiteral("Couldn't copy 1 item"));
    EXPECT_FALSE(status.isHidden());
    EXPECT_TRUE(status.isError());
    EXPECT_EQ(status.text(), "Couldn't copy 1 item");
    EXPECT_TRUE(status.findChild<QProgressBar*>(QStringLiteral("operationProgress"))->isHidden());

    status.clear();
    EXPECT_TRUE(status.isHidden());
    EXPECT_FALSE(status.isError());
    EXPECT_TRUE(status.text().isEmpty());
}

TEST_F(WorkspaceWidgetsTest, OperationStatusClickEmitsClicked) {
    OperationStatus status;
    status.showProgress(QStringLiteral("Moving"), 40);
    QSignalSpy spy(&status, &OperationStatus::clicked);
    QTest::mouseClick(&status, Qt::LeftButton);
    EXPECT_EQ(spy.count(), 1);
    QTest::mouseClick(&status, Qt::RightButton);
    EXPECT_EQ(spy.count(), 1);
}

// --- ComingSoonPage ---------------------------------------------------------

TEST_F(WorkspaceWidgetsTest, ComingSoonPageNamesTheFeature) {
    ComingSoonPage page;
    page.showFeature(QStringLiteral("Grid view"));
    EXPECT_EQ(page.feature(), "Grid view");
    EXPECT_EQ(page.titleLabel()->text(), "Grid view is coming soon");

    page.showFeature(QStringLiteral("Search"));
    EXPECT_EQ(page.titleLabel()->text(), "Search is coming soon");
}

TEST_F(WorkspaceWidgetsTest, ComingSoonPageBackButtonAndEscapeGoBack) {
    ComingSoonPage page;
    QSignalSpy spy(&page, &ComingSoonPage::backRequested);

    page.backButton()->click();
    EXPECT_EQ(spy.count(), 1);

    QAction* escape = nullptr;
    for (QAction* action : page.actions()) {
        if (action->shortcut() == QKeySequence(Qt::Key_Escape))
            escape = action;
    }
    ASSERT_NE(escape, nullptr);
    escape->trigger();
    EXPECT_EQ(spy.count(), 2);
}

// --- DropdownButton ---------------------------------------------------------

TEST_F(WorkspaceWidgetsTest, DropdownButtonOpensItsMenuOnClick) {
    DropdownButton button(QStringLiteral("New"));
    EXPECT_EQ(button.text(), "New");
    EXPECT_EQ(button.popupMode(), QToolButton::InstantPopup);
    EXPECT_EQ(button.sizeHint().height(), Theme::instance().metrics().controlHeight);
    EXPECT_GT(button.sizeHint().width(), button.fontMetrics().horizontalAdvance("New"));
}
