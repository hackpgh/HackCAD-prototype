/**
 * @file
 * The test fit that runs by itself after joints are made or changed (R-WOOD-011 C4), beside the window.
 */
#pragma once

#include "apart_reader.h"
#include "fit_places.h"

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QTimer>

#include <utility>

class Project;

/** Tests the fit of the parts again after every change of a project that has joints; only the latest answer counts. */
class FitTest : public QObject {
    Q_OBJECT
public:
    FitTest(Project &project, QObject *parent);

    /** What the last test found, the largest first. */
    const QList<FitPlace> &places() const { return m_places; }
    /** How many joints were tested. */
    int joints() const { return m_joints; }
    /** Whether the answer is that of the model as it is now. */
    bool isCurrent() const { return m_isCurrent; }
    /** Whether the core could not test the model as it is. */
    bool hasFailed() const { return m_hasFailed; }

    /** Repairs the joint of a place in one step (C5); a refusal comes with refused(). */
    void fix(const FitPlace &place);
    /** Runs a command as soon as no rebuild is running, so that the window does not wait for it. */
    void send(const QString &type, const QJsonObject &args);

signals:
    /** There is an answer, or the one there was is out of date. */
    void changed();
    /** The project was changed by a command of send(). */
    void done();
    /** The core refused it, for this reason. */
    void refused(const QString &reason);

private:
    void ask();
    void read();
    void take(const QJsonObject &answer);
    void sendNext();

    Project &m_project;
    QList<FitPlace> m_places;
    int m_joints = 0;
    bool m_isCurrent = true, m_hasFailed = false;
    QList<std::pair<QString, QJsonObject>> m_waiting;
    QTimer m_soon; ///< Several changes in one go are tested once.
    ApartReader m_reader;
};
