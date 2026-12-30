/**
 * @file
 * The part "Drive" of the panel of links (SCR-MOTION-02.E4): the motor of a joint, its speed, and the handle that turns it by hand.
 */
#pragma once

#include "assembly_links.h"
#include "assembly_mates.h"
#include "widget_forwards.h"

#include <QElapsedTimer>
#include <QString>
#include <QWidget>

class Project;
class QDial;
class WrappedLabel;

/**
 * Shows one joint: a button that puts a motor on it, or the speed of its motor with Run; the Turn handle, which goes round as often as
 * somebody likes; and the value of the joint as a number (A1). It changes nothing: whoever has it listens.
 */
class DriveBox : public QWidget {
    Q_OBJECT
public:
    /** `project` must live longer. */
    explicit DriveBox(const Project &project, QWidget *parent = nullptr);

    /** Shows a joint as it stands, and its motor if it has one. */
    void load(const MateList::Freedom &way, const LinkList::Motor *motor);
    /** Shows another value while the joint moves, and what stops it. */
    void showValue(double value, const QString &why);
    /** Shows whether the motor runs. */
    void showRunning(bool isRunning);

    QDial &handle() const { return *m_handle; }
    QDoubleSpinBox &number() const { return *m_number; }
    QDoubleSpinBox &speed() const { return *m_speed; }
    QPushButton &motor() const { return *m_motor; }
    QPushButton &runButton() const { return *m_run; }
    QString message() const;

signals:
    /** The handle is dragged to a value, in degrees or mm. */
    void dragged(double value);
    /** The handle was let go. */
    void released();
    /** A value was typed, or stepped to with a key; those of one `group` are one step of undo. */
    void valueGiven(double value, const QString &group);
    /** A motor is wanted, or not any longer. */
    void motorWanted(bool isWanted);
    /** Turns per minute, or mm per second. */
    void speedGiven(double speed);
    /** The speed is to be that of the motor part again. */
    void speedFollows();
    /** The motor is to run, or to stop. */
    void runWanted(bool runs);

private:
    void turn(int to);

    const Project &m_project;
    QPushButton *m_motor, *m_run, *m_follow;
    QDoubleSpinBox *m_speed, *m_number;
    QLabel *m_fromPart;
    QDial *m_handle;
    WrappedLabel *m_message;
    QFormLayout *m_form;
    double m_unit = 1, m_perTurn = 360; ///< Of the numbers shown, in mm or degrees; how far one turn of the handle goes.
    double m_value = 0, m_wanted = 0;
    int m_angle = 0;
    bool m_turns = true, m_isShowing = false;
    QString m_group;       ///< Of steps that follow each other quickly.
    QElapsedTimer m_since; ///< The last of them.
};
