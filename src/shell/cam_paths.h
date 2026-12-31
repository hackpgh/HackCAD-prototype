/**
 * @file
 * The toolpaths of the job that the CAM tab shows, which the core works out beside the window (R-CAM-012).
 */
#pragma once

#include "apart_reader.h"
#include "cam_job.h"
#include "ghosts.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>

/** A place that the bit does not get into (R-CAM-010 C7). */
struct UnreachedPlace {
    render::Vec3 at;
    double width = 0; ///< How wide a bit may be to get there, in mm.
    bool isCorner = false;
};

/** Where the bit goes in one operation. */
struct OperationPath {
    QString id;
    render::Lines cuts, above; ///< What it cuts, and how it goes from one place to the next.
    QList<UnreachedPlace> unreached;
};

/**
 * Has the toolpaths of one job, and only as the project is now: outdate() takes them away as soon as something changes, and an answer to
 * what was asked before that is never taken (R-CAM-012 C4, C7).
 */
class CamPaths : public QObject {
    Q_OBJECT
public:
    CamPaths(Project &project, QObject *parent);

    /** Something changed: there are no paths until they are worked out again. */
    void outdate();
    /** Has the paths of this job worked out, unless they are there or on their way. */
    void read(const QString &job, const QJsonArray &machines);
    bool isRunning() const { return m_reader.isRunning(); }

    /** Puts what is known of the paths into the job: the state of each operation, what else it says, and what the model still has to cut. */
    void putInto(CamJob &job) const;
    const QList<OperationPath> &paths() const { return m_paths; }

signals:
    /** The paths are there, or no longer. */
    void changed();

private:
    void take(const QJsonObject &answer);

    QString m_job;          ///< The job of the paths, or of those that are awaited; empty when they are out of date.
    bool m_isThere = false;
    QJsonObject m_answer;   ///< Of the job, without the lines.
    QList<OperationPath> m_paths;
    ApartReader m_reader;   ///< Last, as it delivers to what is above.
};
