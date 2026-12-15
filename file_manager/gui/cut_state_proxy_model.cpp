#include "gui/cut_state_proxy_model.hpp"

#include <QFileSystemModel>

CutStateProxyModel::CutStateProxyModel(QObject* parent)
    : QSortFilterProxyModel(parent)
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
    return QSortFilterProxyModel::data(index, role);
}

void CutStateProxyModel::setFoldersFirst(bool on)
{
    if (on == foldersFirst_)
        return;
    foldersFirst_ = on;
    invalidate();
}

bool CutStateProxyModel::lessThan(const QModelIndex& left, const QModelIndex& right) const
{
    auto* fsModel = qobject_cast<QFileSystemModel*>(sourceModel());
    if (!fsModel)
        return QSortFilterProxyModel::lessThan(left, right);

    return order_.lessThan(*fsModel, left, right, sortOrder() == Qt::DescendingOrder, foldersFirst_);
}
