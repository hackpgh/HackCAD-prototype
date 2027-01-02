/**
 * @file
 * The check for interference in the window (R-ASM-009): it runs beside it, can be stopped, and knows when its result is out of date.
 */
#pragma once

#include "apart_reader.h"
#include "fit_places.h"

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

#include <optional>

class Project;

/** What a check found. Each overlap is a FitPlace whose size is a volume, and whose reason is why it is meant. */
struct Interferences {
    bool placed = false;      ///< Whether it looked at the assembly, or at the parts as they stand in Model.
    int checked = 0;          ///< Bodies.
    QList<FitPlace> overlaps, meant;
    std::optional<FitPlace> nearest; ///< The two with the least room between them; its size is that room.
    QStringList unchecked;    ///< "Knob: it could not be built", for each one.
    QStringList notReached;   ///< What did not get to the end of its joint.
    QString key;              ///< What it looked at.
    QJsonObject stand;        ///< Where parts stood for the check, as AssemblyWork::placedIn() takes it.
};

/** Reads the answer of the view `interference`. */
Interferences interferences(const QJsonObject &answer);
/** The two parts of a pair in an answer of the core, and where they are. */
FitPlace pairOf(const QJsonValue &one);
/** Reads a list of overlaps; the size of each is its volume. */
QList<FitPlace> overlapsOf(const QJsonValue &all);
/** "Wing overlaps Body left by 3.2 cubic millimetres" (SCR-ASM-02 A1). */
QString spokenOverlap(const FitPlace &place);

class InterferenceCheck : public QObject {
    Q_OBJECT
public:
    InterferenceCheck(Project &project, QObject *parent);

    /** Checks the project as it is; `positions` is `shown`, `open` or `closed`. */
    void start(const QString &positions, bool references);
    /** Ends a check that runs, and keeps what was found before. */
    void stop();
    /** Forgets what was found. */
    void clear();

    bool isRunning() const { return m_isWanted; }
    /** The last check ended without a result. */
    bool hasFailed() const { return m_hasFailed; }
    /** Something moved or changed since. */
    bool isOutOfDate() const { return m_isOutOfDate; }
    /** Nothing before the first check. */
    const std::optional<Interferences> &found() const { return m_found; }

signals:
    void changed();

private:
    void read();
    void take(const QJsonObject &answer);
    void compare();

    Project &m_project;
    std::optional<Interferences> m_found;
    QJsonObject m_asked;
    bool m_isWanted = false, m_hasFailed = false, m_isOutOfDate = false;
    ApartReader m_reader; ///< Last, so that it ends first.
};
