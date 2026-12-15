#pragma once

#include <QIcon>
#include <QWidget>

/// Draws one icon at a fixed size. Theme icons pick their color at paint
/// time, so this stays correct when the theme changes.
class IconWidget : public QWidget {
    Q_OBJECT

public:
    IconWidget(const QIcon& icon, int size, QWidget* parent = nullptr);

    void setIcon(const QIcon& icon) { icon_ = icon; update(); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QIcon icon_;
};
