/**
 * @file
 * Motors for printed gears (R-MOT-005, SCR-MOTION-02 E7).
 */
#pragma once

#include <QObject>
#include <QString>

class AssemblyWork;
class LibraryRail;
class Project;
class QMenu;

/**
 * Puts a motor of the library under a gear: "Drive this gear" with the motors, on which side of the part that carries the gear the motor
 * stands, and how far it can move in its holes. Side and movement stay as they were chosen last, until the window closes.
 */
class GearDrive : public QObject {
    Q_OBJECT
public:
    /** The motors that it offers, by their IDs in the library, the smallest first. */
    static constexpr const char *MOTORS[] = {"gear-motor-n20", "stepper-motor-nema-14", "stepper-motor-nema-17", "stepper-motor-nema-23"};

    /** All must live longer. */
    GearDrive(Project &project, AssemblyWork &work, LibraryRail &library, QObject *parent);

    /** Adds "Drive this gear" to the menu of a placed part, when that is a gear that HackCAD made. */
    void addTo(QMenu &menu, const QString &path);
    /** Lists the motors for the gear that turns on a joint, and how they stand. */
    void fill(QMenu &menu, const QString &mate);
    /** Puts a motor of the library on the joint of a gear; false when it cannot be, and why() has the reason. */
    bool drive(const QString &mate, const QString &motor);
    /** Why the last motor could not be put there. */
    const QString &why() const { return m_why; }

signals:
    /** A motor was put there, or not: then `why` has the reason. */
    void done(const QString &why);

private:
    Project &m_project;
    AssemblyWork &m_work;
    LibraryRail &m_library;
    bool m_isOnGearSide = false;
    double m_movement = 1.5; ///< To each side in its holes, in mm; the core's own default, R-MOT-005 C3.
    QString m_why;
};
