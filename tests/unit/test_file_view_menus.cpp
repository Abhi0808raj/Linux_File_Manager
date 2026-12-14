// tests/unit/test_file_view_menus.cpp
//
// FileView additions for workspace v3: the empty-space menu (Sort By, View
// Mode, Show Hidden Files, "coming soon" items), hidden files on by
// default, and creating files from the New menu.

#include <gtest/gtest.h>

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileSystemModel>
#include <QHeaderView>
#include <QMenu>
#include <QSignalSpy>
#include <QTableView>
#include <QTemporaryDir>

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

    static bool writeFile(const QString& path, const QByteArray& data) {
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly)) return false;
        return f.write(data) == data.size();
    }

    static QByteArray readFile(const QString& path) {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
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

// --- uniqueFileName ---------------------------------------------------------

TEST_F(FileViewMenusTest, UniqueFileNameKeepsAFreeName) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    EXPECT_EQ(FileView::uniqueFileName(dir.path(), "notes.txt"), "notes.txt");
}

TEST_F(FileViewMenusTest, UniqueFileNameNumbersBeforeTheExtension) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    ASSERT_TRUE(writeFile(dir.filePath("notes.txt"), "a"));
    EXPECT_EQ(FileView::uniqueFileName(dir.path(), "notes.txt"), "notes 2.txt");

    ASSERT_TRUE(writeFile(dir.filePath("notes 2.txt"), "b"));
    EXPECT_EQ(FileView::uniqueFileName(dir.path(), "notes.txt"), "notes 3.txt");
}

TEST_F(FileViewMenusTest, UniqueFileNameWithoutExtensionOrWithLeadingDot) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    ASSERT_TRUE(writeFile(dir.filePath("README"), ""));
    ASSERT_TRUE(writeFile(dir.filePath(".env"), ""));
    EXPECT_EQ(FileView::uniqueFileName(dir.path(), "README"), "README 2");
    EXPECT_EQ(FileView::uniqueFileName(dir.path(), ".env"), ".env 2");
}

TEST_F(FileViewMenusTest, UniqueFileNameTreatsFoldersAsTaken) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    ASSERT_TRUE(QDir(dir.path()).mkdir("Untitled"));
    EXPECT_EQ(FileView::uniqueFileName(dir.path(), "Untitled"), "Untitled 2");
}

// --- createFile -------------------------------------------------------------

TEST_F(FileViewMenusTest, CreateFileMakesAnEmptyFile) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    QString error;
    ASSERT_TRUE(FileView::createFile(dir.path(), "New Text Document.txt", QString(), &error))
        << error.toStdString();
    const QFileInfo info(dir.filePath("New Text Document.txt"));
    EXPECT_TRUE(info.isFile());
    EXPECT_EQ(info.size(), 0);
}

TEST_F(FileViewMenusTest, CreateFileCopiesTheTemplate) {
    QTemporaryDir dir;
    QTemporaryDir templates;
    ASSERT_TRUE(dir.isValid() && templates.isValid());
    const QByteArray body("# Meeting notes\n\n- \n");
    const QString templatePath = templates.filePath("Notes.md");
    ASSERT_TRUE(writeFile(templatePath, body));

    ASSERT_TRUE(FileView::createFile(dir.path(), "Monday.md", templatePath));
    EXPECT_EQ(readFile(dir.filePath("Monday.md")), body);
    EXPECT_EQ(readFile(templatePath), body);  // template untouched
}

TEST_F(FileViewMenusTest, CreateFileNeverOverwrites) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    ASSERT_TRUE(writeFile(dir.filePath("keep.txt"), "original"));
    QString error;
    EXPECT_FALSE(FileView::createFile(dir.path(), "keep.txt", QString(), &error));
    EXPECT_FALSE(error.isEmpty());
    EXPECT_EQ(readFile(dir.filePath("keep.txt")), "original");
}

TEST_F(FileViewMenusTest, CreateFileRejectsInvalidNames) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    for (const QString& name : {QString(), QStringLiteral("."), QStringLiteral(".."),
                                QStringLiteral("a/b.txt")}) {
        QString error;
        EXPECT_FALSE(FileView::createFile(dir.path(), name, QString(), &error))
            << name.toStdString();
        EXPECT_FALSE(error.isEmpty());
    }
    EXPECT_TRUE(QDir(dir.path()).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).isEmpty());
}

TEST_F(FileViewMenusTest, CreateFileWithMissingTemplateCreatesNothing) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    EXPECT_FALSE(FileView::createFile(dir.path(), "x.docx", dir.filePath("missing.docx")));
    EXPECT_FALSE(QFileInfo::exists(dir.filePath("x.docx")));
}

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

    find(view.backgroundMenu(), "Preview Pane")->trigger();
    find(view.backgroundMenu(), "Open Terminal Here")->trigger();
    QMenu* viewMode = find(view.backgroundMenu(), "View Mode")->menu();
    find(viewMode, "Grid")->trigger();

    ASSERT_EQ(spy.count(), 3);
    EXPECT_EQ(spy.at(0).at(0).toString(), "Preview pane");
    EXPECT_EQ(spy.at(1).at(0).toString(), "Terminal integration");
    EXPECT_EQ(spy.at(2).at(0).toString(), "Grid view");
    EXPECT_TRUE(find(viewMode, "List")->isChecked());
    EXPECT_EQ(view.currentViewMode(), ViewMode::Table);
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
