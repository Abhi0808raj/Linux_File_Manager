#include "controllers/location_input.hpp"

#include <QDir>
#include <QFileInfo>

#include "core/path_input.hpp"

QString typedFolder(const QString& typed)
{
    const std::string expanded = path_input::expandHome(
        QDir::fromNativeSeparators(typed.trimmed()).toStdString(), QDir::homePath().toStdString());
    if (!QFileInfo(QString::fromStdString(expanded)).isDir()) return {};
    return QString::fromStdString(path_input::cleanPath(expanded));
}

QStringList breadcrumbPaths(const QString& path)
{
    QStringList paths;
    for (const std::string& target :
         path_input::crumbPaths(path.toStdString(), QDir::homePath().toStdString())) {
        paths.append(QString::fromStdString(target));
    }
    return paths;
}
