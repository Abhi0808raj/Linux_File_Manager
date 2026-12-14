#pragma once

#include <QString>
#include <QStringList>

class QFrame;
class QLabel;
class QPushButton;
class QVBoxLayout;
class QWidget;
class RadioOption;
class SelectBox;
class SettingCheckBox;
class SettingSwitch;
class SettingsPage;

/**
 * Building blocks for the Settings category panels, so every panel follows
 * the same layout from the design ("Settings content", 16 px between items):
 *
 *   Headline title
 *   "Changes apply immediately and are saved automatically."
 *   FM / Setting row, 1 px divider, FM / Setting row, divider, ...
 *   cards, notes, actions
 *   "Reset this category…"
 *
 * Each add* function appends to the panel's layout and returns the control
 * it made, so the panel can connect it. Rows add their own divider after.
 */
namespace SettingsUi {

struct Panel {
    QWidget*     widget = nullptr;
    QVBoxLayout* layout = nullptr;
};

/// "Changes apply immediately and are saved automatically."
QString defaultNote();

/// A panel with its Headline title and, unless note is empty, the note
/// line under it.
Panel makePanel(const QString& title, const QString& note = defaultNote());

/// FM / Setting row with a trailing FM / Switch; the whole row toggles it.
SettingSwitch* addSwitchRow(QVBoxLayout* layout, const QString& label,
                            const QString& description, bool on);

/// FM / Setting row with a trailing FM / Select holding options; current
/// is the index shown.
SelectBox* addSelectRow(QVBoxLayout* layout, const QString& label,
                        const QString& description, const QStringList& options,
                        int current = 0);

/// A surface-container card (radius large, 20 px padding, 12 px between
/// items) with a Subtitle title and an optional Body description. Add
/// more to the returned layout.
QVBoxLayout* addCard(QVBoxLayout* layout, const QString& title,
                     const QString& description = QString());

/// A Body (on-surface-variant) paragraph that wraps.
QLabel* addNote(QVBoxLayout* layout, const QString& text);

/// FM / Button: variant is "outlined" or "text" (empty = filled). Sized to
/// its text; add it to a layout yourself.
QPushButton* makeButton(const QString& text, const QString& variant, QWidget* parent = nullptr);

/// Plugin status badge: primary-container pill, Caption text.
QLabel* makeBadge(const QString& text, QWidget* parent = nullptr);

/// "Reset this category…" (FM / Button / Text); opens the page's reset
/// confirmation.
QPushButton* addResetButton(QVBoxLayout* layout, SettingsPage* page);

} // namespace SettingsUi

/**
 * One function per category, each in file_manager/gui/settings/. They
 * build the panel's widgets; page is used for "coming soon", reset and
 * jumping to another category.
 */
namespace SettingsPanels {
QWidget* general(SettingsPage* page);
QWidget* appearance(SettingsPage* page);
QWidget* filesAndFolders(SettingsPage* page);
QWidget* previews(SettingsPage* page);
QWidget* fileOperations(SettingsPage* page);
QWidget* plugins(SettingsPage* page);
QWidget* keyboardAndAccessibility(SettingsPage* page);
QWidget* about(SettingsPage* page);
} // namespace SettingsPanels
