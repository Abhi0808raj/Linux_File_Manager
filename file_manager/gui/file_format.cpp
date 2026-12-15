#include "gui/file_format.hpp"

#include <QCoreApplication>
#include <QMimeDatabase>
#include <QStringList>

#include "controllers/home_folder.hpp"
#include "controllers/path_conversion.hpp"
#include "core/display_rules.hpp"

namespace FileFormat {

namespace {
QString tr(const char* text) { return QCoreApplication::translate("FileFormat", text); }
} // namespace

QString size(qint64 bytes, const QLocale& locale)
{
    const display::SizeParts parts = display::sizeParts(bytes);
    if (parts.unit < 0) {
        const qint64 count = qint64(parts.value);
        return count == 1 ? tr("1 byte") : tr("%1 bytes").arg(locale.toString(count));
    }

    static const char* const units[] = {"KB", "MB", "GB", "TB", "PB"};
    const QString number = parts.decimals == 1 ? locale.toString(parts.value, 'f', 1)
                                               : locale.toString(qRound64(parts.value));
    return number + QLatin1Char(' ') + QLatin1String(units[parts.unit]);
}

QString modified(const QDateTime& when, const QDateTime& now, const QLocale& locale)
{
    if (!when.isValid()) return QString();
    const QDate day = when.date();
    const QString time = locale.toString(when.time(), QLocale::ShortFormat);

    if (day == now.date())
        return tr("Today, %1").arg(time);
    if (day == now.date().addDays(-1))
        return tr("Yesterday, %1").arg(time);
    if (day.year() == now.date().year())
        return tr("%1, %2").arg(locale.toString(day, QStringLiteral("d MMM")), time);
    return locale.toString(day, QStringLiteral("d MMM yyyy"));
}

QString kind(const QFileInfo& info)
{
    if (info.isDir()) return tr("Folder");
    static const QMimeDatabase db;
    const QMimeType type = db.mimeTypeForFile(info.fileName(), QMimeDatabase::MatchExtension);
    const QString suffix = info.suffix().toUpper();
    if (type.isDefault())
        return suffix.isEmpty() ? tr("File") : tr("%1 file").arg(suffix);

    // Short names in the design's style ("PNG image", "PDF document",
    // "Markdown"); the system's own descriptions vary by platform.
    const QString name = type.name();
    if (name == QLatin1String("text/markdown")) return tr("Markdown");
    if (name == QLatin1String("application/pdf")) return tr("PDF document");
    if (!suffix.isEmpty()) {
        if (name.startsWith(QLatin1String("image/"))) return tr("%1 image").arg(suffix);
        if (name.startsWith(QLatin1String("video/"))) return tr("%1 video").arg(suffix);
        if (name.startsWith(QLatin1String("audio/"))) return tr("%1 audio").arg(suffix);
    }

    QString comment = type.comment();
    if (comment.isEmpty()) return tr("File");
    comment[0] = comment[0].toUpper();
    return comment;
}

QString itemSummary(int items, int selected, qint64 selectedBytes, const QLocale& locale)
{
    const QString dot = QStringLiteral(" · ");
    QString text = items == 1 ? tr("1 item") : tr("%1 items").arg(locale.toString(items));
    if (selected > 0) {
        text += dot + tr("%1 selected").arg(locale.toString(selected));
        if (selectedBytes > 0) text += dot + size(selectedBytes, locale);
    }
    return text;
}

QString selectionSummary(int files, int folders, qint64 bytes, const QLocale& locale)
{
    QStringList parts;
    if (files > 0)
        parts << (files == 1 ? tr("1 file") : tr("%1 files").arg(locale.toString(files)));
    if (folders > 0)
        parts << (folders == 1 ? tr("1 folder") : tr("%1 folders").arg(locale.toString(folders)));
    if (bytes > 0) parts << size(bytes, locale);
    return parts.join(QStringLiteral(" · "));
}

QString freeOf(qint64 available, qint64 total, const QLocale& locale)
{
    return tr("%1 free of %2").arg(size(available, locale), size(total, locale));
}

QString available(qint64 bytes, const QLocale& locale)
{
    return tr("%1 available").arg(size(bytes, locale));
}

QString folderName(const QString& path)
{
    const display::FolderLabel label = display::folderLabel(toPath(path), toPath(homeFolder()));
    switch (label.kind) {
    case display::FolderKind::Home: return tr("Home");
    case display::FolderKind::Root: return tr("Computer");
    case display::FolderKind::Named: break;
    }
    return toQString(label.name);
}

} // namespace FileFormat
