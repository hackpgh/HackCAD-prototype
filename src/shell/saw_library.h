/**
 * @file
 * The saw of the space, whose cut and way with the grain a part from a stock takes over (R-WOOD-004 C4, C5; A-PROF-1).
 */
#pragma once

#include "latest_job.h"

#include <QJsonObject>
#include <QObject>
#include <QString>

class Settings;

/** A saw, as a step keeps a copy of it. */
struct Saw {
    QString id, name;
    double kerf = 0; ///< What the blade turns into dust at each cut, in mm.
    bool keepsGrain = true;
    bool operator==(const Saw &) const = default;

    static Saw from(const QJsonObject &read);
    /** As the argument `saw` of a step. */
    QJsonObject copy() const;
};

/**
 * The table saw: the one that HackCAD brings, until the space folder says something else. The folder is read beside the window, which
 * never waits for it: it may be slow or away.
 */
class SawLibrary : public QObject {
    Q_OBJECT
public:
    /** Knows the built-in saw; the settings must live longer. */
    explicit SawLibrary(const Settings &settings, QObject *parent = nullptr);

    const Saw &saw() const { return m_saw; }
    /** Looks into the space folder again. */
    void readAgain();

signals:
    /** saw() is different. */
    void changed();

private:
    static Saw read(const QString &space);

    const Settings &m_settings;
    Saw m_saw;
    LatestJob<QString, Saw> m_reading; // last: its thread ends before the rest goes
};
