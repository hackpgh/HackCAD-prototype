/**
 * @file
 * The wires of a board with holes in the properties (SCR-ELEC-01.E8, E9): what is still to connect, the style of the next wire, and
 * what is joined although the circuit keeps it apart.
 */
#pragma once

#include "widget_forwards.h"

#include <QJsonObject>
#include <QString>
#include <QWidget>

class QListWidget;
class QListWidgetItem;

/** Shows what the view `proto_board` says and asks for commands; it changes nothing itself. */
class WireFields : public QWidget {
    Q_OBJECT
public:
    explicit WireFields(QWidget *parent = nullptr);

    /** Shows the connections and wires of a board; `selected` is the wire that is selected on it, if one is. */
    void showBoard(const QJsonObject &board, const QJsonObject &selected);
    /** Marks the connection to make next; an empty one marks none. */
    void showNext(const QJsonObject &next);

signals:
    /** A command for this board; `layout` is still to be added. */
    void commandWanted(const QString &type, const QJsonObject &args);
    /** One of the unmade connections was picked to be made next, by its place among them. */
    void nextWanted(int place);
    void styleWanted(bool flexible);

private:
    QWidget *makeStyle();
    void fill();
    void showWire(const QJsonObject &wire);
    void choose(const QListWidgetItem *item);
    void removeCurrent();

    QJsonObject m_board, m_next, m_wire;
    QLabel *m_heading, *m_words, *m_extras, *m_wireName;
    QListWidget *m_list;
    QPushButton *m_remove;
    QWidget *m_wireBox;
};
