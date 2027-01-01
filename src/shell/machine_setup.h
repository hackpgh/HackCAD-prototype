/**
 * @file
 * A machine while somebody sets it up: each step is worked out by the core, and what reads or writes files runs beside the window (R-CAM-029, R-CAM-030).
 */
#pragma once

#include "latest_job.h"

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>

/** Hands the steps to the core one after the other, each with the machine as the step before left it. */
class MachineSetup : public QObject {
    Q_OBJECT
public:
    /** Where machines are kept and who is there. */
    struct Places {
        QString member; ///< The folder of the member.
        QString space;  ///< That of the space; empty without one.
        QString who;    ///< The name of the member.
    };
    explicit MachineSetup(Places places, QObject *parent = nullptr);
    /** Keeps what nobody saved yet. */
    ~MachineSetup() override;

    /** A new machine without values. */
    void begin();
    /** A new machine like this one, without what is only true of that one. */
    void copy(const QJsonObject &machine);
    void open(const QJsonObject &machine);
    /** Puts in what somebody typed or chose, by a name of `fields` of the schema. */
    void set(const QString &field, const QString &text);
    /** Saves it in the member's folder when something was changed since; `always` also when nothing was. */
    void keep(bool always = false);
    /** Writes the air-cut test. */
    void test(const QString &folder);
    /** What somebody saw and measured, as `report` in the schema. */
    void report(const QJsonObject &seen);
    /** @param replaces `sharedAs` of what the space has and somebody agreed to replace; empty for none */
    void share(const QString &replaces = {});

    /** As `machine_setup` in the schema; the machine is there also after a step that was refused. */
    const QJsonObject &answer() const { return m_answer; }
    QJsonObject machine() const { return m_answer["machine"].toObject(); }
    const Places &places() const { return m_places; }
    /** Whether files are being read or written. */
    bool isRunning() const { return m_job.isRunning() || !m_waiting.isEmpty(); }
    /** Whether the machine has something that is in no file yet. */
    bool isUnsaved() const { return m_isUnsaved; }

signals:
    /** A step is done; `action` as in the schema. */
    void answered(const QString &action);

private:
    void ask(const QString &action, QJsonObject request = {});
    void next();
    void take(const QJsonObject &request, const QJsonObject &answer);
    QJsonObject whole(QJsonObject request) const;

    Places m_places;
    QJsonObject m_answer;
    QList<QJsonObject> m_waiting;
    bool m_isUnsaved = false;
    LatestJob<QJsonObject, QJsonObject> m_job; // last: its thread ends before the rest goes
};
