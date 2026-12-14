#pragma once

#include <filesystem>

#include <QString>

// Core works on std::filesystem paths; Qt strings are UTF-8 on that side.
inline std::filesystem::path toPath(const QString& path)
{
    return std::filesystem::path(path.toStdString());
}

inline QString toQString(const std::filesystem::path& path)
{
    return QString::fromStdString(path.string());
}
