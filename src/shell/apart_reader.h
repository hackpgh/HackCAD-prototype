/**
 * @file
 * Reads a view of the project beside the window (Project::queryApart()), of which only the latest answer counts.
 */
#pragma once

#include "latest_job.h"

#include <QByteArray>
#include <QJsonObject>
#include <QString>

#include <functional>
#include <memory>
#include <optional>

class Project;
struct hc_apart;

/**
 * One view that its owner reads again and again, such as the open sheet. The owner holds it as its last member, as it does a LatestJob.
 */
class ApartReader {
public:
    /** Takes an answer on the window's thread; empty when the core failed. */
    using Deliver = std::function<void(const QJsonObject &answer)>;

    ApartReader(Project &project, const QString &view, Deliver deliver);

    /** Starts to read with these arguments; what was asked before is no longer wanted. False when the core refused, as while it rebuilds. */
    bool read(const QJsonObject &args);
    /** What was asked is no longer wanted. */
    void cancel() { m_job.cancel(); }
    /** Whether an answer is awaited. */
    bool isRunning() const { return m_job.isRunning(); }

private:
    Project &m_project;
    QString m_view;
    LatestJob<std::shared_ptr<hc_apart>, std::optional<QByteArray>> m_job;
};
