#pragma once

#include <QString>
#include <QStringList>

class QWidget;

// What FileActions needs from the file view. FileView implements it, so the
// controllers never include a gui header.
class FileViewContext {
public:
    virtual ~FileViewContext() = default;

    // The folder shown now; empty before the first navigation.
    virtual QString currentPath() const = 0;
    // Absolute paths of the selected entries.
    virtual QStringList selectedPaths() const = 0;

    virtual void navigateTo(const QString& path) = 0;
    // Re-read the current folder after a change on disk.
    virtual void refresh() = 0;

    // Dim the entries waiting on a cut, or undim them all.
    virtual void setCutPaths(const QStringList& paths) = 0;
    virtual void clearCutPaths() = 0;

    // Opens the Properties dialog; false when the metadata can't be read.
    virtual bool showProperties(const QString& path) = 0;

    // Parent for message boxes and input dialogs.
    virtual QWidget* dialogParent() = 0;
};
