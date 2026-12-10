#pragma once
#include <QIdentityProxyModel>
#include <QSet>
#include <QString>

// Marks items that were Cut (pending a Paste). Views read IsCutRole and
// dim only the item's icon, per the design: cut items stay operable, so
// their text keeps full contrast.
class CutStateProxyModel : public QIdentityProxyModel {
    Q_OBJECT
public:
    enum Role { IsCutRole = Qt::UserRole + 100 };

    explicit CutStateProxyModel(QObject* parent = nullptr);

    void setCutPaths(const QSet<QString>& paths);   // emits dataChanged
    void clearCutPaths();                            // emits dataChanged
    bool isCut(const QString& absolutePath) const;

    QVariant data(const QModelIndex& index, int role) const override;

private:
    QSet<QString> cutPaths_;
};
