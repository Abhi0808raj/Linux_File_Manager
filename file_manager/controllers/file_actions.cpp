// Core before Qt: Qt's <cassert> assert macro breaks ErrorHandler::assert().
#include "core/file_creation.hpp"
#include "core/file_operations.hpp"
#include "core/file_system.hpp"

#include "controllers/file_actions.hpp"
#include "controllers/file_view_context.hpp"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QInputDialog>
#include <QMessageBox>
#include <QProcess>
#include <QUrl>

namespace {

// Core works on std::filesystem paths; Qt strings are UTF-8 on that side.
fs::path toPath(const QString& path)
{
    return fs::path(path.toStdString());
}

QString toQString(const fs::path& path)
{
    return QString::fromStdString(path.string());
}

} // namespace

FileActions::FileActions(FileViewContext& view, QObject* parent)
    : QObject(parent)
    , view_(view)
{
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
    const QString unique = QString::fromStdString(
        FileCreation::uniqueFileName(toPath(dir), suggested.toStdString()));
    bool ok = false;
    const QString name = QInputDialog::getText(
        view_.dialogParent(), tr("New File"), tr("File name:"),
        QLineEdit::Normal, unique, &ok).trimmed();
    if (!ok || name.isEmpty())
        return;  // cancelled — no-op

    const std::error_code ec =
        FileCreation::createFile(toPath(dir), name.toStdString(), toPath(templatePath));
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
    std::vector<fs::path> sources;
    for (const QString& src : clipboard_.paths())
        sources.push_back(toPath(src));
    const ClipboardOperation op = clipboard_.operation();
    const auto mode = op == ClipboardOperation::Copy
        ? FileOperations::TransferMode::Copy
        : FileOperations::TransferMode::Move;

    QStringList failures;
    for (const auto& failure : FileOperations::paste(sources, mode, toPath(view_.currentPath()))) {
        failures << QStringLiteral("%1 → %2")
                        .arg(toQString(failure.source), toQString(failure.destination));
    }

    if (op == ClipboardOperation::Cut) {
        clipboard_.clear();
        view_.clearCutPaths();
    }

    if (!failures.isEmpty()) {
        QMessageBox::critical(view_.dialogParent(), tr("Paste Failed"),
                              tr("The following items could not be pasted:\n%1")
                                  .arg(failures.join(QLatin1Char('\n'))));
    }

    view_.refresh();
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

    if (!FileOperations::rename(toPath(path), newName.trimmed().toStdString())) {
        QMessageBox::critical(view_.dialogParent(), tr("Rename Failed"),
                              tr("Could not rename '%1' to '%2'.").arg(path, newName.trimmed()));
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
