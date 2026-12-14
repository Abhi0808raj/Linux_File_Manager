#pragma once

#include <QFrame>

class QLabel;
class QProgressBar;
class QToolButton;

/**
 * FM / Progress (Figma 7:854): a file operation's title, a 6 px track and
 * one detail line, with icon buttons on the right.
 *   Preparing  indeterminate track, Cancel
 *   Running    Pause, Cancel
 *   Paused     neutral track, Resume, Cancel
 *   Complete   full track, Dismiss
 * Exposed to assistive technology as a progress bar with value text.
 */
class ProgressCard : public QFrame {
    Q_OBJECT

public:
    enum class State { Preparing, Running, Paused, Complete };

    explicit ProgressCard(QWidget* parent = nullptr);

    void setState(State state);
    State state() const { return state_; }
    void setTitle(const QString& title);
    void setDetail(const QString& detail);
    /// 0..100. Ignored while preparing (the track is indeterminate).
    void setPercent(int percent);

    QString title() const;
    QString detail() const;
    QToolButton* pauseButton() const { return pause_; }
    QToolButton* resumeButton() const { return resume_; }
    QToolButton* cancelButton() const { return cancel_; }
    QToolButton* dismissButton() const { return dismiss_; }
    QProgressBar* track() const { return track_; }

signals:
    void pauseRequested();
    void resumeRequested();
    void cancelRequested();
    void dismissRequested();

private:
    QToolButton* makeButton(const QString& icon, const QString& name);
    void updateTrack();

    State state_ = State::Preparing;
    int percent_ = 0;
    QLabel* title_ = nullptr;
    QLabel* detail_ = nullptr;
    QProgressBar* track_ = nullptr;
    QToolButton* pause_ = nullptr;
    QToolButton* resume_ = nullptr;
    QToolButton* cancel_ = nullptr;
    QToolButton* dismiss_ = nullptr;
};
