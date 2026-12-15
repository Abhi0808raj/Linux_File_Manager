// Core before Qt: Qt's <cassert> assert macro breaks ErrorHandler::assert().
#include "core/file_creation.hpp"
#include "core/file_operations.hpp"
#include "core/file_system.hpp"

#include "controllers/file_actions.hpp"
#include "controllers/file_operation_queue.hpp"
#include "controllers/file_view_context.hpp"
#include "controllers/path_conversion.hpp"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QInputDialog>
#include <QMessageBox>
#include <QProcess>
#include <QUrl>

FileActions::FileActions(FileViewContext& view, QObject* parent)
    : QObject(parent)
    , view_(view)
    , queue_(new FileOperationQueue(this))
{
    // Reload the folder when a finished job changed it.
    connect(queue_, &FileOperationQueue::operationFinished, this, [this](FileOperation* op) {
        const QString here = QDir::cleanPath(view_.currentPath());
        bool touched = QDir::cleanPath(op->destination()) == here;
        if (op->kind() == FileOperation::Kind::Move) {
            for (const QString& source : op->sources())
                touched = touched || QDir::cleanPath(QFileInfo(source).absolutePath()) == here;
        }
        if (touched)
            view_.refresh();
    });
}

void FileActions::onFolderProperties()
{
    const QString path = view_.currentPath();
    if (path.isEmpty())
        return;
    if (!view_.showProperties(path)) {
        QMessageBox::critical(view_.dialogParent(), tr("Properties"),
                              tr("Could not read metadata for '%1'.").arg(path));
    }
}

void FileActions::newFile(const QString& templatePath)
{
    const QString dir = view_.currentPath();
    if (dir.isEmpty())
        return;

    const QString suggested = templatePath.isEmpty()
        ? tr("New Text Document.txt")
        : QFileInfo(templatePath).fileName();
    const QString unique = toQString(
        FileCreation::uniqueFileName(toPath(dir), toPath(suggested).string()));
    bool ok = false;
    const QString name = QInputDialog::getText(
        view_.dialogParent(), tr("New File"), tr("File name:"),
        QLineEdit::Normal, unique, &ok).trimmed();
    if (!ok || name.isEmpty())
        return;  // cancelled — no-op

    const std::error_code ec =
        FileCreation::createFile(toPath(dir), toPath(name).string(), toPath(templatePath));
    if (ec) {
        const QString error = ec == std::errc::invalid_argument
            ? tr("'%1' is not a valid file name.").arg(name)
            : QString::fromStdString(ec.message());
        QMessageBox::critical(view_.dialogParent(), tr("New File Failed"),
                              tr("Could not create '%1'.\n%2").arg(name, error));
        return;
    }
    view_.refresh();
}

bool FileActions::folderExists(const QString& path)
{
    return QDir(path).exists();
}

void FileActions::onOpen()
{
    const QStringList paths = view_.selectedPaths();
    if (paths.size() != 1)
        return;
    openPath(paths.first());
}

void FileActions::openPath(const QString& path)
{
    QString resolved = path;
    QFileInfo fi(resolved);
    if (!fi.symLinkTarget().isEmpty())
        resolved = fi.symLinkTarget();

    QFileInfo resolvedInfo(resolved);
    if (resolvedInfo.isDir()) {
        view_.navigateTo(resolved);
    } else {
        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(resolved))) {
            QMessageBox::critical(view_.dialogParent(), tr("Open Failed"),
                                  tr("Could not open '%1'.").arg(resolved));
        }
    }
}

void FileActions::onOpenWith()
{
    const QStringList paths = view_.selectedPaths();
    if (paths.size() != 1)
        return;

    const QString path = paths.first();

    // Try the platform application chooser via xdg-open
    qint64 pid = 0;
    if (QProcess::startDetached(QStringLiteral("xdg-open"), {path}, QString(), &pid)) {
        return;  // launched successfully
    }

    // Fall back to asking the user for an application command
    bool ok = false;
    const QString command = QInputDialog::getText(
        view_.dialogParent(), tr("Open With"),
        tr("Enter application command:"),
        QLineEdit::Normal, QString(), &ok);

    if (!ok || command.trimmed().isEmpty())
        return;  // cancelled or empty — no-op

    if (!QProcess::startDetached(command.trimmed(), {path})) {
        QMessageBox::critical(view_.dialogParent(), tr("Open With Failed"),
                              tr("Could not launch application '%1'.").arg(command.trimmed()));
    }
}

void FileActions::onCopy()
{
    clipboard_.set(view_.selectedPaths(), ClipboardOperation::Copy);
    view_.clearCutPaths();
}

void FileActions::onCut()
{
    const QStringList paths = view_.selectedPaths();
    clipboard_.set(paths, ClipboardOperation::Cut);
    view_.setCutPaths(paths);
}

void FileActions::onPaste()
{
    const QList<QString> sources = clipboard_.paths();
    const QString destination = view_.currentPath();
    if (sources.isEmpty() || destination.isEmpty())
        return;
    const bool cut = clipboard_.operation() == ClipboardOperation::Cut;

    // Returns at once: the copy or move runs on a worker thread, and the
    // window reports progress, asks about name conflicts and shows failures.
    queue_->enqueue(cut ? FileOperation::Kind::Move : FileOperation::Kind::Copy,
                    sources, destination);

    // Cut items are on their way; they can't be pasted a second time.
    if (cut) {
        clipboard_.clear();
        view_.clearCutPaths();
    }
}

void FileActions::onRename()
{
    const QStringList paths = view_.selectedPaths();
    if (paths.size() != 1)
        return;

    const QString path = paths.first();
    const QString oldName = QFileInfo(path).fileName();

    bool ok = false;
    const QString newName = QInputDialog::getText(
        view_.dialogParent(), tr("Rename"),
        tr("New name:"),
        QLineEdit::Normal, oldName, &ok);

    if (!ok || newName.trimmed().isEmpty() || newName.trimmed() == oldName)
        return;  // cancelled or unchanged — no-op

    if (!FileOperations::rename(toPath(path), toPath(newName.trimmed()).string())) {
        // A case-only rename "exists" on a case-insensitive disk, so it is not a name clash.
        const bool taken = QFileInfo::exists(QFileInfo(path).dir().filePath(newName.trimmed()))
                           && newName.trimmed().compare(oldName, Qt::CaseInsensitive) != 0;
        QMessageBox::critical(view_.dialogParent(), tr("Rename Failed"),
                              taken ? tr("A file named '%1' already exists.").arg(newName.trimmed())
                                    : tr("Could not rename '%1' to '%2'.").arg(path, newName.trimmed()));
    } else {
        view_.refresh();
    }
}

void FileActions::onDelete()
{
    const QStringList paths = view_.selectedPaths();
    if (paths.isEmpty())
        return;

    // Confirmation dialog
    QString confirmMsg;
    if (paths.size() == 1) {
        confirmMsg = tr("Delete '%1'?").arg(QFileInfo(paths.first()).fileName());
    } else {
        confirmMsg = tr("Delete %1 items?").arg(paths.size());
    }

    const int result = QMessageBox::question(
        view_.dialogParent(), tr("Confirm Delete"), confirmMsg,
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

    if (result != QMessageBox::Yes)
        return;

    std::vector<fs::path> targets;
    for (const QString& path : paths)
        targets.push_back(toPath(path));

    QStringList failures;
    for (const fs::path& failed : FileOperations::removeAll(targets))
        failures << toQString(failed);

    if (!failures.isEmpty()) {
        QMessageBox::critical(view_.dialogParent(), tr("Delete Failed"),
                              tr("Could not delete the following items:\n%1")
                                  .arg(failures.join(QLatin1Char('\n'))));
    }

    view_.refresh();
}

void FileActions::onNewFolder()
{
    bool ok = false;
    const QString name = QInputDialog::getText(
        view_.dialogParent(), tr("New Folder"),
        tr("Folder name:"),
        QLineEdit::Normal, QStringLiteral("New Folder"), &ok);

    if (!ok || name.trimmed().isEmpty())
        return;  // cancelled — no-op

    const QString targetPath = QDir(view_.currentPath()).filePath(name.trimmed());
    if (!FileSystem::createDirectory(toPath(targetPath))) {
        QMessageBox::critical(view_.dialogParent(), tr("New Folder Failed"),
                              tr("Could not create folder '%1'.").arg(targetPath));
    } else {
        view_.refresh();
    }
}

void FileActions::onProperties()
{
    const QStringList paths = view_.selectedPaths();
    if (paths.size() != 1)
        return;

    const QString path = paths.first();
    if (!view_.showProperties(path)) {
        QMessageBox::critical(view_.dialogParent(), tr("Properties"),
                              tr("Could not read metadata for '%1'.").arg(path));
    }
}
