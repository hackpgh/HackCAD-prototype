/**
 * @file
 * The jumper that is selected on a board, in the properties (SCR-ELEC-02.E15, R-ELEC-018).
 */
#pragma once

#include "widget_forwards.h"

#include <QJsonObject>
#include <QString>
#include <QWidget>

class LengthField;
class Project;
class WrappedLabel;

/** Shows one of the `jumpers` of the view `board`; it changes nothing itself. */
class JumperFields : public QWidget {
    Q_OBJECT
public:
    explicit JumperFields(Project &project);

    /** Shows a jumper; without one the panel is hidden. */
    void showJumper(const QJsonObject &jumper);

signals:
    /** A command for this board; `layout` is still to be added. */
    void commandWanted(const QString &type, const QJsonObject &args);
    /** A trace is wanted in its place. */
    void traceWanted(const QString &jumper);
    /** It shall be a `wire` or a `resistor`. */
    void partWanted(const QString &jumper, const QString &part);

private:
    LengthField *measure(const QString &key, const QString &name, const QString &spoken);

    QJsonObject m_jumper;
    QLabel *m_heading, *m_length;
    LengthField *m_size, *m_drill;
    QPushButton *m_part, *m_trace, *m_remove;
    WrappedLabel *m_note;
};
