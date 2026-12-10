#pragma once

#include <QFrame>

class QLineEdit;

/**
 * FM / Field with a leading search icon (Figma 7:426): surface-container
 * fill, 1 px outline, 2 px primary border while focused, height from
 * density/controlHeight. Searching is not wired yet.
 */
class SearchField : public QFrame {
    Q_OBJECT

public:
    explicit SearchField(const QString& placeholder, QWidget* parent = nullptr);

    QLineEdit* lineEdit() const { return edit_; }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void applyMetrics();

    QLineEdit* edit_ = nullptr;
};
