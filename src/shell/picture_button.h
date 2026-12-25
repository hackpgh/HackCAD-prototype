/**
 * @file
 * A button with a picture beside its name.
 */
#pragma once

#include <QPushButton>

#include <functional>

class QPainter;

/** A button whose picture is drawn in the colour of its letters and grows with them. */
class PictureButton : public QPushButton {
    Q_OBJECT
public:
    /** Draws the picture in a square with a side of SIDE. */
    using Draw = std::function<void(QPainter &painter, const QPalette &palette)>;
    static constexpr int SIDE = 20;

    PictureButton(const QString &text, Draw draw, QWidget *parent);

protected:
    void initStyleOption(QStyleOptionButton *option) const override;
    void changeEvent(QEvent *event) override;

private:
    QIcon picture(const QPalette &palette, int side) const;
    void fitIcon();

    Draw m_draw;
};

/** For a PictureButton that shows and hides something: an eye, or one that is closed. */
void drawEye(QPainter &painter, const QPalette &palette, bool isOpen);
