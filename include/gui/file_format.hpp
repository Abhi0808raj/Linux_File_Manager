#pragma once

#include <QDateTime>
#include <QFileInfo>
#include <QLocale>
#include <QString>

// Text formats used by the file list, sidebar and status line, as shown in
// the Figma workspace frame ("24 KB", "Today, 10:42", "PNG image").
namespace FileFormat {

/// Decimal units (1 KB = 1000 bytes), one decimal below 10 ("2.4 MB"),
/// whole numbers from 10 up ("24 KB"). Under 1 KB: "512 bytes".
QString size(qint64 bytes, const QLocale& locale = QLocale());

/// "Today, 10:42", "Yesterday, 09:10", "3 Feb, 14:05" (same year),
/// "3 Feb 2024" (other years). Time uses the locale's short format.
QString modified(const QDateTime& when,
                 const QDateTime& now = QDateTime::currentDateTime(),
                 const QLocale& locale = QLocale());

/// "Folder" for directories, otherwise the file type's description
/// ("PNG image", "PDF document"), or "File" if unknown.
QString kind(const QFileInfo& info);

/// "6 items", "6 items · 1 selected · 24 KB". selectedBytes counts files only;
/// the size part is left out when it is 0.
QString itemSummary(int items, int selected, qint64 selectedBytes,
                    const QLocale& locale = QLocale());

/// Several selected items, for the preview pane: "3 files · 4.2 MB",
/// "2 files · 1 folder · 24 KB", "2 folders". bytes counts files only and
/// is left out when it is 0.
QString selectionSummary(int files, int folders, qint64 bytes,
                         const QLocale& locale = QLocale());

/// "42 GB free of 256 GB"
QString freeOf(qint64 available, qint64 total, const QLocale& locale = QLocale());

/// "42 GB available"
QString available(qint64 bytes, const QLocale& locale = QLocale());

/// Display name for a folder: "Home" for the home folder, "Computer" for
/// the file system root, otherwise the folder name.
QString folderName(const QString& path);

} // namespace FileFormat
