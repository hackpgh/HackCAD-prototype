#include "apart_reader.h"

#include "project.h"

#include <QJsonDocument>

#include <memory>
#include <optional>
#include <utility>

ApartReader::ApartReader(Project &project, const QString &view, Deliver deliver)
    : m_project(project), m_view(view),
      m_job([](const std::shared_ptr<hc_apart> &apart, const JobToken &token) { return Project::readApart(*apart, token.flag()); },
            [](const std::shared_ptr<hc_apart> &) { return true; },
            [deliver = std::move(deliver)](const std::shared_ptr<hc_apart> &, std::optional<QByteArray> read) {
                const auto answer = read ? QJsonDocument::fromJson(*read).object() : QJsonObject();
                if (!answer[u"stopped"].toBool())
                    deliver(answer);
            }) {}

bool ApartReader::read(const QJsonObject &args) {
    QString reason;
    auto apart = m_project.queryApart(m_view, QJsonDocument(args).toJson(QJsonDocument::Compact), &reason);
    if (!apart) {
        m_job.cancel();
        return false;
    }
    m_job.start(std::move(apart));
    return true;
}
