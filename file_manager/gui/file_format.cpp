#include "gui/file_format.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QMimeDatabase>

namespace FileFormat {

namespace {
QString tr(const char* text) { return QCoreApplication::translate("FileFormat", text); }
} // namespace

QString size(qint64 bytes, const QLocale& locale)
{
    if (bytes < 0) bytes = 0;
    if (bytes < 1000)
        return bytes == 1 ? tr("1 byte") : tr("%1 bytes").arg(locale.toString(bytes));

    static const char* const units[] = {"KB", "MB", "GB", "TB", "PB"};
    double value = static_cast<double>(bytes);
    int unit = -1;
    while (value >= 1000.0 && unit < 4) {
        value /= 1000.0;
        ++unit;
    }
    // 999.96 KB rounds to "1000 KB"; show it as "1.0 MB" instead.
    if (value >= 999.5 && unit < 4) {
        value /= 1000.0;
        ++unit;
    }

    QString number;
    if (value < 9.95) {
        number = locale.toString(value, 'f', 1);
        const QString zero = QString(locale.decimalPoint()) + locale.zeroDigit();
        if (number.endsWith(zero)) number.chop(zero.size());
    } else {
        number = locale.toString(qRound64(value));
    }
    return number + QLatin1Char(' ') + QLatin1String(units[unit]);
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
    const QString clean = QDir::cleanPath(path);
    if (clean == QDir::cleanPath(QDir::homePath())) return tr("Home");
    if (QDir(clean).isRoot()) return tr("Computer");
    const QString name = QFileInfo(clean).fileName();
    return name.isEmpty() ? clean : name;
}

} // namespace FileFormat
