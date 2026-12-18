/**
 * @file
 * The switch of the bodies while a sketch is open, SCR-SKETCH-01.E13 (R-SKT-048).
 */
#pragma once

#include <QAbstractButton>

class Settings;

/**
 * A small button at the right end of the hint bar that is a picture of a solid box: on while the bodies show in the open sketch,
 * with a frame and a background, and without them while they are hidden (R-SKT-048 C1, C9). It is the member's setting
 * Settings::showsBodiesInSketch(), which a click changes. Its tooltip says what a click does, and shows when the pointer rests on it
 * and when the keyboard reaches it (C2).
 */
class BodiesButton : public QAbstractButton {
    Q_OBJECT
public:
    explicit BodiesButton(Settings &settings, QWidget *parent = nullptr);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;

private:
    void showState(bool shown);
};
