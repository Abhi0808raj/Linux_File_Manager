#pragma once

#include <QString>

class FileOperation;

// Wording for file operations, shared by the status line, FM / Progress
// and the File operations screen (Figma 24:1087, 24:2235, 7:854).
namespace OperationText {

/// "Copying 12 items", "Moving 1 item"
QString heading(const FileOperation& op);
/// FM / Progress title: "Preparing to copy 12 items", "Copying 12 items · 64%",
/// "Paused · 64%", "12 items copied", "Copy cancelled"
QString title(const FileOperation& op);
/// FM / Progress detail: "Calculating size…",
/// "report.pdf · 128 MB of 200 MB · About 8 seconds left",
/// "128 MB of 200 MB copied to Backup Drive", "Copied to Backup Drive / Documents"
QString detail(const FileOperation& op);
/// Card summary: "64% · 128 MB of 200 MB · About 8 seconds remaining"
QString summary(const FileOperation& op);
/// "Documents → Backup Drive / Documents"
QString route(const FileOperation& op);
/// Status line: "Copying 3 items · 42%", "2 files could not be copied · Review"
QString status(const FileOperation& op);
/// "2 files could not be copied", "1 file could not be moved"
QString failureTitle(const FileOperation& op);
/// "report.pdf — destination is read-only"
QString failureLine(const QString& relativePath, const QString& reason);
/// "10 items copied successfully. Retrying affects only the failed files."
QString failureNote(const FileOperation& op);
/// "About 8 seconds", "About 3 minutes", "About 2 hours"
QString timeLeft(qint64 seconds);
/// "Backup Drive / Documents": the folder and its parent's display names.
QString place(const QString& folder);

} // namespace OperationText
