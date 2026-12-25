/**
 * @file
 * The question that a sketch dropped on the open sketch asks, DLG-SKETCH-05: add its lines, or show it as a reference.
 */
#pragma once

#include "floating_card.h"

#include <QJsonArray>
#include <QList>
#include <QPoint>
#include <QString>

class CardButton;
class QAbstractButton;
class QJsonObject;
class QLabel;
class QWidget;

/** What to do with a sketch in the open one, R-SKT-040. */
enum class OverlayUse {
    add,      ///< Its shapes are copied into the open sketch.
    reference ///< It is shown to line up with, and is never part of the open sketch.
};

/**
 * DLG-SKETCH-05 (R-SKT-040 C2 to C4): two choices with a picture each, at the place of the drop. None is chosen before; the question has
 * the focus, and the arrow keys and Tab go from there to the choices. The card asks for nothing itself: whoever has it shows what a
 * choice would do while hovered() names it, and does it on chosen().
 */
class OverlayCard : public FloatingCard {
    Q_OBJECT
public:
    /** A hidden card over a view. `needsWindow`: over a picture that is drawn into the view's own window. */
    OverlayCard(QWidget &view, bool needsWindow);

    /** Asks about a sketch as the view sketch_overlay of the core gives it, at a point of the view and inside its edges. */
    void open(const QJsonObject &sketch, const QPoint &at);
    /** Hides it, and nothing else. */
    void close();
    /** Does not lie over another child of the view, such as the cube and its buttons in the corner. */
    void keepClearOf(QWidget &other);
    /** The button of a choice. */
    QAbstractButton *button(OverlayUse use) const;

signals:
    /** I1: the pointer or the focus is on this choice now. */
    void hovered(OverlayUse use);
    /** It is on none any more. */
    void left();
    /** A choice was clicked; the card is hidden already. */
    void chosen(OverlayUse use);
    /** I2: Esc in the card. */
    void closed();

protected:
    QList<QAbstractButton *> buttons() const override;
    QColor lineColour() const override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    /** A choice: its picture, its name and a line about it. */
    struct Choice {
        CardButton *button;
        QLabel *picture, *line;
    };
    Choice choice(const QString &name, const QString &line, OverlayUse use);
    /** As large as the interface scale and in the colours of the theme. */
    void drawPictures();
    void fit();

    QJsonArray m_added, m_shown; ///< What the pictures of the two choices show.
    QPoint m_at; ///< Where it was dropped, in the view.
    QWidget *m_clearOf = nullptr;
    QLabel *m_question;
    Choice m_add, m_reference;
};
