#pragma once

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
 * UI only for now: controls change on screen but nothing is saved or
 * applied. Actions that are not built ask the window for the "coming
 * soon" screen through comingSoonRequested().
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
    /// Reset confirmation, 23:341). Resetting is not built yet; both of its
    /// buttons close it.
    void confirmReset();

    /// For panels: asks the window to show "<feature> is coming soon".
    void requestComingSoon(const QString& feature) { emit comingSoonRequested(feature); }

signals:
    void comingSoonRequested(const QString& feature);

private:
    QListWidget*    categories_ = nullptr;
    QStackedWidget* panels_     = nullptr;
};
