#pragma once

#include <QAbstractButton>
#include <QComboBox>

/**
 * Controls used on the Settings pages (Figma page 03, "Complete flows &
 * preferences"). They are painted in C++ from theme tokens, like the tabs
 * and sidebar items: Qt stylesheets cannot draw a switch thumb, a radio dot
 * or a focus ring offset from the control. Colors are read at paint time,
 * so they follow Light/Dark changes.
 *
 * All of them only change their own state for now; nothing is saved or
 * applied yet.
 */

/// FM / Switch (Figma 7:812): 52 x 24 track. On = primary track with an
/// on-primary thumb on the right; Off = surface-container-high track with a
/// 1 px outline (drawn 2 px, half inside) and an outline thumb on the left.
/// Takes focus from the keyboard only; the whole setting row is its click
/// target. Focus ring 2 px, 2 px offset.
class SettingSwitch : public QAbstractButton {
    Q_OBJECT

public:
    explicit SettingSwitch(QWidget* parent = nullptr);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
};

/// FM / Checkbox (Figma 7:795) with its clickable label: 18 px box in a
/// 24 px target, 16 px gap, Body text. On = primary box with an on-primary
/// check; Off = 2 px on-surface-variant border.
class SettingCheckBox : public QAbstractButton {
    Q_OBJECT

public:
    explicit SettingCheckBox(const QString& text, QWidget* parent = nullptr);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
};

/// FM / Radio option (Figma 21:665): a 220 x 40 tile with a 20 px ring,
/// 10 px dot and Body label. Selected = primary-container fill. Options
/// that share a parent are exclusive; arrow keys move between them.
class RadioOption : public QAbstractButton {
    Q_OBJECT

public:
    explicit RadioOption(const QString& text, QWidget* parent = nullptr);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
};

/// FM / Select (Figma 21:640): 240 px wide, height from
/// density/controlHeight, Body text, trailing 20 px chevron. Focus and
/// Open use a 2 px primary border. The box itself is styled by the
/// stylesheet (QComboBox[variant="select"]); this adds the chevron and the
/// focus border, which QSS cannot draw without shifting the text.
class SelectBox : public QComboBox {
    Q_OBJECT

public:
    explicit SelectBox(QWidget* parent = nullptr);

    void showPopup() override;
    void hidePopup() override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    bool open_ = false;
};
