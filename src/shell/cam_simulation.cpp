#include "cam_simulation.h"

#include "hackcad/hc_api.h"
#include "project.h"

#include <QJsonDocument>
#include <QJsonObject>

#include <atomic>
#include <memory>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int LOOK = 100; ///< Ms.

} // namespace

// trace: R-CAM-020.C12
CamSimulation::CamSimulation(Project &project, QObject *parent)
    : QObject(parent), m_project(project),
      m_run(
          [](const Input &input, const JobToken &token) -> QByteArray {
              std::pair<std::atomic<double> *, const JobToken *> told{input.progress.get(), &token};
              const char *report = nullptr;
              const auto hear = [](void *user, double done) -> int {
                  const auto &[progress, stop] = *static_cast<decltype(told) *>(user);
                  progress->store(done);
                  return stop->isCancelled() ? 1 : 0;
              };
              return hc_run_simulation(input.taken.get(), hear, &told, &report) == HC_OK ? QByteArray(report) : QByteArray();
          },
          [](const Input &) { return true; }, // whether it is still up to date is seen by its key
          [this](const Input &input, const QByteArray &report) {
              m_look.stop();
              m_result = SimulatedJob::from(report);
              m_reason = m_result.isComplete ? QString() : m_result.reason.isEmpty() ? tr("It could not be worked out.") : m_result.reason;
              m_taken = m_result.isComplete ? input.taken : nullptr;
              m_progress.reset();
              emit changed();
          },
          QThread::LowPriority) {
    m_look.setInterval(LOOK);
    connect(&m_look, &QTimer::timeout, this, &CamSimulation::progressed);
}

bool CamSimulation::start(const QString &job, const QJsonArray &machines) {
    clear();
    m_job = job;
    const QJsonObject request{{u"job"_s, job}, {u"machines"_s, machines}};
    m_taken = m_project.takeSimulation(QJsonDocument(request).toJson(QJsonDocument::Compact), &m_reason);
    if (m_taken) {
        m_progress = std::make_shared<std::atomic<double>>(0);
        m_run.start({m_taken, m_progress});
        m_look.start();
    }
    emit changed();
    return m_taken != nullptr;
}

void CamSimulation::cancel() {
    if (isRunning())
        clear();
}

void CamSimulation::clear() {
    m_run.cancel();
    m_look.stop();
    m_taken.reset();
    m_result = {};
    m_progress.reset();
    m_reason.clear();
    if (!std::exchange(m_job, QString()).isEmpty())
        emit changed();
}
