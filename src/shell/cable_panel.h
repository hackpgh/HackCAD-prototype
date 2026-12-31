/**
 * @file
 * The cable of a connection in the panel of the tool Wiring (SCR-ELEC-06 E6, R-ELEC-037).
 */
#pragma once

#include "widget_forwards.h"

#include <QJsonObject>
#include <QPair>
#include <QString>
#include <QWidget>

class LengthField;
class Project;
class WrappedLabel;

/**
 * Asks how a cable travels where a joint moves one of its ends, and shows the cable of the connection that is chosen: how thick it is,
 * how far it may be bent, and the points that it goes through. Changes nothing itself.
 */
class CablePanel : public QWidget {
    Q_OBJECT
public:
    explicit CablePanel(Project &project);

    /** Takes the answer of the view `wiring_list` and the row of it that is chosen, or an empty one. Hidden when there is nothing to ask or show. */
    void showList(const QJsonObject &list, const QJsonObject &row);
    /** The two pins of the connection that it asks about or shows. */
    QPair<QString, QString> connection() const { return {m_from, m_to}; }

signals:
    /** A command for the core. */
    void wanted(const QString &command, const QJsonObject &args);
    /** What is still missing for one, as a sentence. */
    void told(const QString &problem);

private:
    void showWords();
    void showPoints();
    void travel(const QString &way);
    void change(const QString &key, const QJsonValue &value);
    void addPoint();

    Project &m_project;
    WrappedLabel *m_words, *m_facts;
    LengthField *m_thickness, *m_bend;
    QPushButton *m_free, *m_chain, *m_make, *m_remove, *m_add;
    QWidget *m_points = nullptr;
    QVBoxLayout *m_pointRows;
    QString m_from, m_to;   ///< The ends of what is shown.
    QJsonObject m_cable;    ///< Empty while these wires are in no cable.
    QJsonObject m_question; ///< Empty while nothing is asked of it.
    QJsonObject m_carrier;  ///< The cable chain that it is in.
};
