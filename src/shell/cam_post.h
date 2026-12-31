/**
 * @file
 * Making the files of a machining job beside the window (R-CAM-023 to R-CAM-027).
 */
#pragma once

#include "latest_job.h"
#include "post_report.h"

#include <QByteArray>
#include <QJsonObject>
#include <QObject>
#include <QString>

#include <memory>

class Project;
struct hc_post;
struct hc_simulation;

/** Checks a job afresh each time it is asked, and saves its files when the question names a folder. It keeps the last answer. */
class CamPost : public QObject {
    Q_OBJECT
public:
    explicit CamPost(Project &project, QObject *parent);

    /** What is asked of the core, a `post_request` of hc_schema.json, and what was simulated of the job; null for nothing. */
    struct Question {
        QJsonObject request;
        std::shared_ptr<hc_simulation> simulation;
    };
    /** Asks; the question before is given up. When the core does not take it, the report is blocked with why. */
    void ask(const Question &question);
    bool isRunning() const { return m_run.isRunning(); }

signals:
    void answered(const PostReport &report);

private:
    Project &m_project;
    LatestJob<std::shared_ptr<hc_post>, QByteArray> m_run; ///< Last, as it delivers to what is above.
};
