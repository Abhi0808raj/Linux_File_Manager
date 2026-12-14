#pragma once

#include <QFrame>
#include <QTimer>

class IconWidget;
class QLabel;
class QPushButton;

/**
 * FM / Toast (Figma 21:701): a brief, non-blocking message at the bottom
 * of the window. Inverse surface with Overlay elevation and one text
 * action in inverse-primary.
 *   Success  hides after 6 s, but never while hovered or focused
 *   Error    adds the error icon and stays until dismissed
 * Messages are announced to screen readers (politely, errors assertively).
 *
 * The toast floats over its parent. It sits at the bottom left of its
 * anchor (the content column in the window), or at the bottom centre of
 * the parent without one.
 */
class Toast : public QFrame {
    Q_OBJECT

public:
    enum class Kind { Success, Error };

    explicit Toast(QWidget* parent);

    /// Shows message with one action (e.g. tr("Dismiss"), tr("Details")).
    /// Replaces any toast already showing.
    void showMessage(const QString& message, const QString& action, Kind kind = Kind::Success);
    /// Hides the toast.
    void dismiss();
    /// Places the toast inside anchor's bottom-left corner. anchor must be
    /// a descendant of the toast's parent.
    void setAnchor(QWidget* anchor);

    QString message() const;
    Kind kind() const { return kind_; }
    QPushButton* actionButton() const { return action_; }
    /// For tests: the auto-hide delay in ms (6000).
    static constexpr int kTimeoutMs = 6000;

signals:
    /// The action button was clicked. The toast hides itself first.
    void actionTriggered();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    void place();
    void restartTimer();

    QWidget* anchor_ = nullptr;
    Kind kind_ = Kind::Success;
    IconWidget* icon_ = nullptr;
    QLabel* label_ = nullptr;
    QPushButton* action_ = nullptr;
    QTimer timer_;
};
