#pragma once

#include <QWidget>

class IconWidget;
class QLabel;
class QProgressBar;

/**
 * FM / Operation status (Figma 100:2563): the copy / move indicator in the
 * status line. Hidden until a transfer reports in:
 *   Running  96 px progress track + "Copying 3 files · 42%"
 *   Error    error icon + "2 files could not be copied · Review"
 * Clicking it emits clicked(); the owner opens the File operations view.
 * MainWindow drives it from FileOperationQueue (paste runs in the
 * background).
 */
class OperationStatus : public QWidget {
    Q_OBJECT

public:
    explicit OperationStatus(QWidget* parent = nullptr);

    /// Shows the running state. percent is clamped to 0..100; a negative
    /// percent shows an indeterminate track.
    void showProgress(const QString& label, int percent);
    /// Shows the error state with message.
    void showError(const QString& message);
    /// Hides the indicator.
    void clear();

    QString text() const;
    bool isError() const { return error_; }

signals:
    void clicked();

protected:
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    QProgressBar* progress_ = nullptr;
    IconWidget*   icon_     = nullptr;
    QLabel*       label_    = nullptr;
    bool          error_    = false;
};
