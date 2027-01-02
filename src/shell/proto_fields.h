/**
 * @file
 * The settings of a board with holes (SCR-ELEC-01.E6): the part that is selected or held, and what the rails carry.
 */
#pragma once

#include "widget_forwards.h"

#include <QJsonObject>
#include <QString>
#include <QWidget>

/** Shows what the views `proto_board` and `hole_preview` say and asks for commands; it changes nothing itself. */
class ProtoFields : public QWidget {
    Q_OBJECT
public:
    explicit ProtoFields(QWidget *parent = nullptr);

    /** Shows the part that is selected on a board, and the rails of the board. */
    void showBoard(const QJsonObject &board, const QString &selected);
    /** Says how many legs of the part that is held land in free holes; empty when none is held (R-ELEC-004 C8). */
    void showHeld(const QJsonObject &preview);

    /** Says why parts of the circuit are not on this breadboard; those that are on it are left out of the list (R-ELEC-045 C4). */
    void showMissing(const QJsonArray &leftOut);

signals:
    /** A command for this board; `layout` is still to be added. */
    void commandWanted(const QString &type, const QJsonObject &args);

private:
    QWidget *makePart();
    QWidget *makeRails();
    QWidget *makeMissing();
    void showPart();
    void showRails();
    void place();

    QJsonObject m_board, m_part;
    QWidget *m_partBox, *m_railsBox, *m_missingBox;
    QListWidget *m_missing; ///< Made with its box.
    QLabel *m_name, *m_span, *m_legs, *m_holes;
    QLineEdit *m_value, *m_hole, *m_toHole;
    QWidget *m_fields, *m_buttons;
    QFormLayout *m_form, *m_rails;
};
