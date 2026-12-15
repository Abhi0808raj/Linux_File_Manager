#pragma once

#include <QList>
#include <QWidget>

class QListWidget;
class QStackedWidget;

/**
 * Settings (Figma page 03, "FM / Settings · <Category>", e.g. 23:644).
 * Opened from the sidebar as a "Settings" tab; it replaces the Places
 * sidebar and the content column:
 *
 *   Settings categories   240 px panel, "SETTINGS" header, one FM /
 *                         Navigation item per category
 *   Settings content      the category's panel, scrolled when taller than
 *                         the window (one file per category in file_manager/gui/settings)
 *
 * Controls that are wired save through a controller as they change; the
 * rest only change on screen. Actions that are not built ask the window
 * for the "coming soon" screen through comingSoonRequested().
 */
class SettingsPage : public QWidget {
    Q_OBJECT

public:
    enum class Category {
        General,
        Appearance,
        FilesAndFolders,
        Previews,
        FileOperations,
        Plugins,
        KeyboardAndAccessibility,
        About,
    };
    Q_ENUM(Category)

    explicit SettingsPage(QWidget* parent = nullptr);

    void showCategory(Category category);
    Category currentCategory() const;
    /// The scrolled panel of a category (for tests).
    QWidget* panel(Category category) const;

    /// "Reset this category…": opens the reset confirmation (FM / Settings ·
    /// Reset confirmation, 23:1341). "Reset category" calls resetCategory()
    /// for the category shown when it opened; Cancel changes nothing.
    void confirmReset();

    /// Restores the category's saved preferences to their defaults and
    /// rebuilds its panel so the controls show them. A category resets only
    /// once it has a reset function in the constructor's table.
    void resetCategory(Category category);

    /// Rebuilds the category's panel so its controls show the saved values,
    /// after one was changed outside Settings (e.g. the Preview Pane menu item).
    void reloadCategory(Category category);

    /// For panels: asks the window to show "<feature> is coming soon".
    void requestComingSoon(const QString& feature) { emit comingSoonRequested(feature); }

signals:
    void comingSoonRequested(const QString& feature);

private:
    using Factory = QWidget* (*)(SettingsPage*);
    struct Entry {
        Factory make;
        void (*reset)();  // nullptr: nothing saved in this category yet
    };
    QWidget* makeContent(Factory make);

    QList<Entry>    entries_;
    QListWidget*    categories_ = nullptr;
    QStackedWidget* panels_     = nullptr;
};
