#include "gui/cut_state_proxy_model.hpp"

#include <QFileSystemModel>

CutStateProxyModel::CutStateProxyModel(QObject* parent)
    : QIdentityProxyModel(parent)
{
}

void CutStateProxyModel::setCutPaths(const QSet<QString>& paths)
{
    cutPaths_ = paths;
    if (rowCount() > 0 && columnCount() > 0) {
        emit dataChanged(index(0, 0),
                         index(rowCount() - 1, columnCount() - 1),
                         {IsCutRole, Qt::DecorationRole});
    }
}

void CutStateProxyModel::clearCutPaths()
{
    cutPaths_.clear();
    if (rowCount() > 0 && columnCount() > 0) {
        emit dataChanged(index(0, 0),
                         index(rowCount() - 1, columnCount() - 1),
                         {IsCutRole, Qt::DecorationRole});
    }
}

bool CutStateProxyModel::isCut(const QString& absolutePath) const
{
    return cutPaths_.contains(absolutePath);
}

QVariant CutStateProxyModel::data(const QModelIndex& index, int role) const
{
    if (role == IsCutRole) {
        auto* fsModel = qobject_cast<QFileSystemModel*>(sourceModel());
        if (!fsModel) return false;
        return isCut(fsModel->filePath(mapToSource(index)));
    }
    return QIdentityProxyModel::data(index, role);
}
