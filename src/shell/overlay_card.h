/**
 * @file
 * The question that a sketch or a library part dropped on the open sketch asks, DLG-SKETCH-05: add its lines, or show it as a reference.
 */
#pragma once

#include "floating_card.h"
#include "overlay_use.h"
#include "seen_from.h"

#include <QJsonArray>
#include <QList>
#include <QPoint>
#include <QString>

class CardButton;
class Project;
class QAbstractButton;
class QJsonObject;
class QLabel;
class QWidget;

/**
 * DLG-SKETCH-05 (R-SKT-040 C2 to C4): two choices with a picture each, at the place of the drop. None is chosen before; the question has
 * the focus, and the arrow keys and Tab go from there to the choices. The card asks for nothing itself: whoever has it shows what a
 * choice would do while hovered() names it, and does it on chosen(). For a library part, the sides that it can be seen from stand
 * above the choices (E3), and both pictures follow them.
 */
class OverlayCard : public FloatingCard {
    Q_OBJECT
public:
    /** A hidden card over a view. The project gives the shapes of parts. `needsWindow`: over a picture that is drawn into the view's own window. */
    OverlayCard(Project &project, QWidget &view, bool needsWindow);

    /** Asks about a sketch as the view sketch_overlay of the core gives it, at a point of the view and inside its edges. */
    void open(const QJsonObject &sketch, const QPoint &at);
    /** Asks about a library part, `part` being its file, size and settings, for an open sketch; the choices wait for its shapes. */
    void openPart(const QString &sketch, const QJsonObject &part, const QString &name, const ShapeChoice &choice, const QPoint &at);
    /** The side of the part and its shape. */
    const SeenFrom &seen() const { return *m_seen; }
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
    /** Another side was chosen for the part, or the inner edges. */
    void sideChosen();
    /** I2: Esc in the card. */
    void closed();

protected:
    QList<QAbstractButton *> buttons() const override;
    QColor lineColour() const override;
    bool arrowKey(int key) override;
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
    void ask(const QString &question, const QPoint &at);
    void showShape();

    QJsonArray m_added, m_shown; ///< What the pictures of the two choices show.
    QPoint m_at; ///< Where it was dropped, in the view.
    QWidget *m_clearOf = nullptr;
    QLabel *m_question;
    SeenFrom *m_seen;
    bool m_isPart = false; ///< The question is about a library part.
    Choice m_add, m_reference;
};
