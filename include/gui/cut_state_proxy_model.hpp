#pragma once
#include <QSet>
#include <QSortFilterProxyModel>
#include <QString>

#include "controllers/file_order.hpp"

// Marks items that were Cut (pending a Paste). Views read IsCutRole and
// dim only the item's icon, per the design: cut items stay operable, so
// their text keeps full contrast.
//
// It also sorts the list (FileOrder), so "Folders first" holds for
// every column and both directions: QFileSystemModel's own sort puts folders
// first only by Name (not on macOS) and Size, and reverses them for descending.
class CutStateProxyModel : public QSortFilterProxyModel {
    Q_OBJECT
public:
    enum Role { IsCutRole = Qt::UserRole + 100 };

    explicit CutStateProxyModel(QObject* parent = nullptr);

    void setCutPaths(const QSet<QString>& paths);   // emits dataChanged
    void clearCutPaths();                            // emits dataChanged
    bool isCut(const QString& absolutePath) const;

    QVariant data(const QModelIndex& index, int role) const override;

    // Settings > Files & folders > "Folders first"; on by default. Re-sorts
    // only when it changes.
    void setFoldersFirst(bool on);
    bool foldersFirst() const { return foldersFirst_; }

protected:
    bool lessThan(const QModelIndex& left, const QModelIndex& right) const override;

private:
    QSet<QString> cutPaths_;
    bool foldersFirst_ = true;
    FileOrder order_;
};
