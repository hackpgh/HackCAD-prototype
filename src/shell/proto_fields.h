/**
 * @file
 * The settings of a board with holes (SCR-ELEC-01.E6): the part that is selected or held, and what the rails carry.
 */
#pragma once

#include <QJsonObject>
#include <QString>
#include <QWidget>

class QComboBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QPushButton;

/** Shows what the views `proto_board` and `hole_preview` say and asks for commands; it changes nothing itself. */
class ProtoFields : public QWidget {
    Q_OBJECT
public:
    explicit ProtoFields(QWidget *parent = nullptr);

    /** Shows the part that is selected on a board, and the rails of the board. */
    void showBoard(const QJsonObject &board, const QString &selected);
    /** Says how many legs of the part that is held land in free holes; empty when none is held (R-ELEC-004 C8). */
    void showHeld(const QJsonObject &preview);

signals:
    /** A command for this board; `layout` is still to be added. */
    void commandWanted(const QString &type, const QJsonObject &args);

private:
    QWidget *makePart();
    QWidget *makeRails();
    void showPart();
    void showRails();
    void place();

    QJsonObject m_board, m_part;
    QWidget *m_partBox, *m_railsBox;
    QLabel *m_name, *m_span, *m_legs, *m_holes;
    QLineEdit *m_value, *m_hole, *m_toHole;
    QWidget *m_fields, *m_buttons;
    QFormLayout *m_form, *m_rails;
};
