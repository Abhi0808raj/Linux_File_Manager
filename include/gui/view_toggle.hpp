#pragma once

#include <QFrame>

class QButtonGroup;
class QToolButton;

/**
 * FM / View toggle (Figma 100:2551): a segmented List / Grid switch inside
 * a 1 px outlined pill. The selected view uses the primary-container fill.
 * Buttons are controlHeight square, so the toggle follows density.
 *
 * Clicking a segment emits viewRequested(); the owner decides whether the
 * view actually changes and calls setView() to reflect it.
 */
class ViewToggle : public QFrame {
    Q_OBJECT

public:
    enum class View { List, Grid };
    Q_ENUM(View)

    explicit ViewToggle(QWidget* parent = nullptr);

    View view() const { return view_; }
    void setView(View view);

    QToolButton* button(View view) const;

signals:
    void viewRequested(ViewToggle::View view);

private:
    void applyMetrics();

    QButtonGroup* group_ = nullptr;
    QToolButton* list_ = nullptr;
    QToolButton* grid_ = nullptr;
    View view_ = View::List;
};
