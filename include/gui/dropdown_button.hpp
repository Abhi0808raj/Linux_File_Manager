#pragma once

#include <QToolButton>

/**
 * FM / Dropdown button (Figma 100:2498): a tonal pill with a label and a
 * trailing chevron that opens its menu on press. Used for the toolbar's
 * "New" menu.
 *
 * Painted in C++ rather than by the stylesheet: the tonal hover and pressed
 * states are a state layer over the primary-container fill, which Qt
 * stylesheets cannot stack. Height follows density/controlHeight.
 */
class DropdownButton : public QToolButton {
    Q_OBJECT

public:
    explicit DropdownButton(const QString& text, QWidget* parent = nullptr);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    int leftPadding() const;
};
