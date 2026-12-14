#pragma once

#include <filesystem>

#include <QFile>
#include <QString>

// Same bytes Qt's own file classes use (UTF-8; NFD on disk / NFC in QString on macOS), so names match.
// shortcut: non-UTF-8 byte names come back with U+FFFD in Qt 6 either way; fix if such names need support.
inline std::filesystem::path toPath(const QString& path)
{
    return std::filesystem::path(QFile::encodeName(path).toStdString());
}

inline QString toQString(const std::filesystem::path& path)
{
    return QFile::decodeName(QByteArray::fromStdString(path.string()));
}
