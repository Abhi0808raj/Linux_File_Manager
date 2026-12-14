#pragma once

#include <QDialog>

#include "core/file_transfer.hpp"

class QCheckBox;
class QPushButton;

/**
 * FM / Dialog State=Conflict (Figma 7:898): "A file named report.pdf
 * already exists". Compares the incoming and existing items and offers
 * Cancel transfer, Skip, Keep both and Replace, plus "Apply to the
 * remaining N conflicts" when more are coming.
 *
 * Dismissing it (Escape, closing the window) cancels the transfer; it
 * never replaces. Keep both has the initial focus because it loses nothing.
 */
class ConflictDialog : public QDialog {
    Q_OBJECT

public:
    ConflictDialog(const QString& incoming, const QString& existing, int remaining,
                   QWidget* parent = nullptr);

    transfer::Resolution resolution() const { return resolution_; }
    bool applyToAll() const;

    QPushButton* cancelButton() const { return cancel_; }
    QPushButton* skipButton() const { return skip_; }
    QPushButton* keepBothButton() const { return keepBoth_; }
    QPushButton* replaceButton() const { return replace_; }
    QCheckBox* applyToAllBox() const { return applyAll_; }

private:
    void choose(transfer::Resolution resolution);

    transfer::Resolution resolution_ = transfer::Resolution::Cancel;
    QPushButton* cancel_ = nullptr;
    QPushButton* skip_ = nullptr;
    QPushButton* keepBoth_ = nullptr;
    QPushButton* replace_ = nullptr;
    QCheckBox* applyAll_ = nullptr;
};
