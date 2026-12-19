/**
 * @file
 * The buttons in the hint bar that start a sketch on an origin plane.
 */
#pragma once

#include <QList>
#include <QPushButton>
#include <QString>
#include <QWidget>

/**
 * "Top (XY)", "Front (XZ)" and "Right (YZ)", SCR-SKETCH-01.E15: while the tool Sketch waits for a face or a plane, they reach a plane
 * that the bodies hide or that is hard to hit (R-SKT-051 C2). Pointing at one or focusing it asks for that plane to be lit (C3), a
 * click or Enter for the sketch on it (C4). They take the keys only by Tab, so that a click leaves them with the view.
 */
class PlaneButtons : public QWidget {
    Q_OBJECT
public:
    explicit PlaneButtons(QWidget *parent = nullptr);

    /** The button of an origin plane, "top", "front" or "right"; null for another id. */
    QPushButton *button(const QString &plane) const;

signals:
    /** The plane under the pointer or the focus; empty when neither is on a button. */
    void lit(const QString &plane);
    /** The sketch is wanted on this plane. */
    void chosen(const QString &plane);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    /** Lights the hovered button's plane, else the focused one's, else none. */
    void light();

    QList<QPushButton *> m_buttons;
    QPushButton *m_hovered = nullptr;
};
