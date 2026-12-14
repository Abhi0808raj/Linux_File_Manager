#pragma once

#include <QFrame>
#include <QList>
#include <QPair>

class QHBoxLayout;
class QLineEdit;
class QStackedLayout;

/**
 * FM / Breadcrumb (Figma 21:796): the current location as clickable path
 * segments separated by chevrons, current folder emphasised. Paths under
 * the home folder start at "Home"; others at "Computer". At most three
 * segments are shown; deeper paths start with "…".
 *
 * Ctrl+L (via startEditing) or a click on empty space switches to a path
 * field: Enter goes there, Escape or leaving the field cancels. A path
 * that is not a folder keeps the field open with an error border.
 */
class BreadcrumbBar : public QFrame {
    Q_OBJECT

public:
    explicit BreadcrumbBar(QWidget* parent = nullptr);

    void setPath(const QString& path);
    QString path() const { return path_; }

    /// Visible segments as (label, path) pairs, for the current path.
    static QList<QPair<QString, QString>> segments(const QString& path);

public slots:
    void startEditing();

signals:
    void pathRequested(const QString& path);

protected:
    void mousePressEvent(QMouseEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void rebuild();
    void commitEdit();
    void cancelEdit();
    void setError(bool error);
    void applyMetrics();

    QString path_;
    QStackedLayout* stack_ = nullptr;
    QWidget* crumbs_ = nullptr;
    QHBoxLayout* crumbLayout_ = nullptr;
    QLineEdit* edit_ = nullptr;
};
