#pragma once

#include <QWidget>

class QLabel;
class QPushButton;

/**
 * Temporary screen for features that are designed but not built yet
 * (grid view, split view, preview pane, terminal, search, settings, file
 * operations). It replaces the content column with an FM / State panel
 * card (Figma 7:971): info badge, "<Feature> is coming soon", a short note
 * and "Back to files". Escape also goes back.
 *
 * One instance is reused for every feature: call showFeature(name).
 * Remove it once the last of those features ships.
 */
class ComingSoonPage : public QWidget {
    Q_OBJECT

public:
    explicit ComingSoonPage(QWidget* parent = nullptr);

    /// Sets the feature name shown in the title, e.g. tr("Grid view").
    void showFeature(const QString& feature);
    QString feature() const { return feature_; }

    QLabel* titleLabel() const { return title_; }
    QPushButton* backButton() const { return back_; }

signals:
    void backRequested();

private:
    QString feature_;
    QLabel* title_ = nullptr;
    QPushButton* back_ = nullptr;
};
