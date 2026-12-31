#include "cam_post.h"

#include "hackcad/hc_api.h"
#include "project.h"

#include <QJsonDocument>

#include <memory>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** Nothing is posted that could not be checked. */
PostReport blockedBy(const QString &why) {
    PostReport report;
    report.state = u"blocked"_s;
    report.reasons << PostReason{.code = u"unchecked"_s, .text = why, .setup = {}, .operation = {}, .value = {}, .moment = {}};
    return report;
}

} // namespace

// trace: R-CAM-023.C8
CamPost::CamPost(Project &project, QObject *parent)
    : QObject(parent), m_project(project),
      m_run(
          [](const std::shared_ptr<hc_post> &taken, const JobToken &token) -> QByteArray {
              const char *report = nullptr;
              const auto stop = [](void *user) -> int { return static_cast<const JobToken *>(user)->isCancelled() ? 1 : 0; };
              return hc_run_post(taken.get(), stop, const_cast<JobToken *>(&token), &report) == HC_OK ? QByteArray(report) : QByteArray();
          },
          [](const std::shared_ptr<hc_post> &) { return true; },
          [this](const std::shared_ptr<hc_post> &, const QByteArray &answer) {
              const auto report = PostReport::from(answer);
              emit answered(report.state.isEmpty() || report.state == "stopped"_L1 ? blockedBy(tr("The job could not be checked. Try again.")) : report);
          },
          QThread::LowPriority) {}

void CamPost::ask(const Question &question) {
    QString why;
    auto taken = m_project.takePost(QJsonDocument(question.request).toJson(QJsonDocument::Compact), question.simulation.get(), &why);
    if (taken) {
        m_run.start(std::move(taken));
        return;
    }
    m_run.cancel();
    emit answered(blockedBy(why));
}
