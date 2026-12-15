#pragma once

#include <QObject>
#include <QString>

#include "controllers/clipboard_manager.hpp"

class FileOperationQueue;
class FileViewContext;
class FileViewTestAccess;

// The file actions of the context menus and the File menu: open, copy,
// cut, paste, rename, delete, new file/folder, properties. Acts on the
// view's selection and folder through FileViewContext; the file system
// work happens in core.
class FileActions : public QObject {
    Q_OBJECT

    // Test-only: lets the context-menu tests preload the clipboard.
    friend class FileViewTestAccess;

public:
    explicit FileActions(FileViewContext& view, QObject* parent = nullptr);

    const ClipboardManager& clipboard() const { return clipboard_; }

    // Copies and moves started by Paste run here, off the UI thread.
    FileOperationQueue* queue() const { return queue_; }

    // Opens a folder in the view, or a file with its default application
    // (symlinks followed). Shows an error box when that fails.
    void openPath(const QString& path);

    // Creates a file in the current folder: empty when templatePath is
    // empty, otherwise a copy of the template. Asks for the name first.
    // Naming and creation live in core (FileCreation).
    void newFile(const QString& templatePath = QString());

    // True when path is a folder on disk. Synchronous: blocks on a slow share.
    static bool folderExists(const QString& path);

public slots:
    void onOpen();
    void onOpenWith();
    void onCopy();
    void onCut();
    void onPaste();
    void onRename();
    void onDelete();
    void onNewFolder();
    void onProperties();
    void onFolderProperties();

private:
    FileViewContext& view_;
    ClipboardManager clipboard_;
    FileOperationQueue* queue_ = nullptr;  // owned; paste jobs
};
