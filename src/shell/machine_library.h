/**
 * @file
 * The machines that a job can be cut on (R-CAM-004).
 */
#pragma once

#include "latest_job.h"

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>

class Settings;

/** A machine as its file describes it. */
struct CamMachine {
    QString id, name;
    bool isReady = false;
    QString shortly;  ///< The first of `missing`, with how many more there are.
    QString missing;  ///< What keeps files from being written for it, such as "travel missing"; empty when it is ready.
    QJsonObject read; ///< All of it, as the views `jobs` and `job_plan` take it.

    static CamMachine from(const QJsonObject &read);
    bool operator==(const CamMachine &) const = default;
};

/**
 * The machines that HackCAD brings, those of the space and the member's own. The folders are read beside the window, which never waits
 * for them; until then the built-in ones are there.
 */
class MachineLibrary : public QObject {
    Q_OBJECT
public:
    /** Knows the built-in machines; the settings must live longer. */
    explicit MachineLibrary(const Settings &settings, QObject *parent = nullptr);

    const QList<CamMachine> &machines() const { return m_machines; }
    /** The machine with this ID; null for none. */
    const CamMachine *find(const QString &id) const;
    /** Looks into the folders again, also when one of them is another one. */
    void readAgain();
    bool isReading() const { return m_reading.isRunning(); }

signals:
    /** machines() is different. */
    void changed();
    /** The folders were read; machines() may be as before. */
    void lookedUp();

private:
    struct Folders {
        QString space, member;
        bool operator==(const Folders &) const = default;
    };
    static QList<CamMachine> read(const Folders &folders);
    Folders folders() const;

    const Settings &m_settings;
    QList<CamMachine> m_machines;
    LatestJob<Folders, QList<CamMachine>> m_reading; // last: its thread ends before the rest goes
};
