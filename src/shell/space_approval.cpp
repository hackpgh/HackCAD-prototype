#include "space_approval.h"

#include "hackcad/hc_api.h"
#include "library_parts.h"
#include "settings.h"
#include "translations.h"

#include <QJsonDocument>
#include <QJsonObject>

#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

/** Stores a choice in the space folder. Gives why it was refused, or nothing. Runs beside the windows. */
QString store(const QString &folder, bool ask) {
    const QJsonObject change{{u"do"_s, u"askForApproval"_s}, {u"ask"_s, ask}, {u"space"_s, folder}};
    const auto status = hc_change_space_library(QJsonDocument(change).toJson(QJsonDocument::Compact).constData());
    return status == HC_OK ? QString() : coreWords(QString::fromUtf8(hc_last_error()));
}

} // namespace

/** What the thread that reads and writes a folder shares with its owner, which may be gone before the folder answers. */
struct SpaceApproval::Job {
    std::mutex mutex;
    std::condition_variable done;
    SpaceApproval *owner = nullptr;
    QString folder;
    std::optional<bool> wanted;               ///< The choice to store next: the last one counts.
    bool again = false;                       ///< To be read once more.
    bool writes = false, stored = false;      ///< A choice is or was being stored; one was.
    bool finished = false;
    State state = State::Offline;
    bool asks = false;
    QString refusal;
};

SpaceApproval::SpaceApproval(const Settings &settings, QObject *parent) : QObject(parent), m_settings(settings) {
    m_patience.setSingleShot(true);
    m_patience.setInterval(PATIENCE);
    connect(&m_patience, &QTimer::timeout, this, [this] {
        m_state = State::Offline; // until it answers after all
        emit changed();
    });
}

SpaceApproval::~SpaceApproval() {
    if (!m_job)
        return;
    std::unique_lock lock(m_job->mutex);
    if (m_job->writes && m_state != State::Offline)
        m_job->done.wait_for(lock, std::chrono::milliseconds(PATIENCE), [this] { return m_job->finished; });
    m_job->owner = nullptr;
}

/** Whatever the folder still answers is no longer wanted; a choice for it is stored all the same. */
void SpaceApproval::leave() {
    if (m_job) {
        const std::lock_guard lock(m_job->mutex);
        m_job->owner = nullptr;
    }
    m_job.reset();
    m_patience.stop();
}

void SpaceApproval::reload() {
    const auto folder = m_settings.spaceFolder();
    if (folder != m_folder) {
        leave();
        m_folder = folder;
        m_state = folder.isEmpty() ? State::None : State::Reading;
        m_asks = false;
    } else if (m_state == State::Offline) {
        m_state = State::Reading;
    }
    m_refusal.clear();
    if (!folder.isEmpty()) {
        const auto job = std::make_shared<Job>();
        job->again = true;
        start(job);
    }
    emit changed();
}

void SpaceApproval::set(bool ask) {
    if (m_state != State::Admin)
        return;
    m_asks = ask;
    m_refusal.clear();
    const auto job = std::make_shared<Job>();
    job->wanted = ask;
    job->writes = true;
    start(job);
    emit changed();
}

/** Has a job done: by the thread that is at work on the folder, so that two never write to it, or by a new one. */
void SpaceApproval::start(const std::shared_ptr<Job> &job) {
    m_patience.start();
    if (m_job) {
        const std::lock_guard lock(m_job->mutex);
        if (!m_job->finished) {
            if (job->wanted)
                m_job->wanted = job->wanted;
            m_job->writes = m_job->writes || job->writes;
            m_job->again = m_job->again || job->again;
            return;
        }
        job->stored = m_job->stored; // which finish() would have told
        m_job->owner = nullptr;
    }
    m_job = job;
    job->owner = this;
    job->folder = m_folder;
    // Not a QThread, which has to end before the app does: a drive that hangs would keep the app from closing.
    std::thread([job] {
        std::unique_lock lock(job->mutex);
        while (job->wanted || job->again) {
            const auto wanted = std::exchange(job->wanted, {});
            job->again = false;
            lock.unlock();
            const auto refusal = wanted ? store(job->folder, *wanted) : QString();
            const auto space = LibraryParts(LibraryParts::Reading{.space = job->folder, .member = {}, .cache = {}, .who = {}, .patienceMs = PATIENCE}).space();
            lock.lock();
            if (wanted) {
                job->refusal = refusal;
                job->stored = job->stored || refusal.isEmpty();
            }
            job->state = space.state != u"reached"_s ? State::Offline : space.admin ? State::Admin : State::NotAdmin;
            job->asks = space.askForApproval;
        }
        job->finished = true;
        job->done.notify_all();
        if (job->owner)
            QMetaObject::invokeMethod(job->owner, [job] {
                if (job->owner) // which only its own thread changes
                    job->owner->finish(job);
            }, Qt::QueuedConnection);
    }).detach();
}

/** Uses what the folder has. */
void SpaceApproval::finish(const std::shared_ptr<Job> &job) {
    m_job.reset();
    m_patience.stop();
    m_state = job->state;
    if (m_state != State::Offline)
        m_asks = job->asks;
    m_refusal = job->refusal;
    emit changed();
    if (job->stored)
        emit switched();
}
