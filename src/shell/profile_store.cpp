#include "profile_store.h"

#include <QCryptographicHash>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>

namespace {

constexpr int SCHEMA = 1, RETRY = 10000;
// A name of its own, as the folder may have other files of the member.
constexpr QLatin1StringView FILE_NAME("hackcad-settings.json");

/** Writes a file completely or not at all. */
bool writeFile(const QString &path, const QByteArray &text) {
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(text) == text.size() && file.commit();
}

/** Brings a file and these settings together, in both directions; nothing when the folder is away. Runs beside the windows. */
std::optional<ProfileValues> synchroniseFile(const QString &folder, const ProfileValues &values) {
    const QDir place(folder);
    if (!place.exists())
        return {};
    const auto path = place.filePath(FILE_NAME);
    ProfileValues stored;
    bool newer = false;
    if (QFile file(path); file.exists()) {
        if (!file.open(QIODevice::ReadOnly))
            return {};
        const auto text = file.readAll();
        if (file.error() != QFileDevice::NoError)
            return {};
        file.close();
        if (const auto read = readProfile(text, newer)) {
            stored = *read;
        } else {
            qWarning() << "The settings in the profile folder can't be read and are replaced.";
            QFile::remove(path + QStringLiteral(".damaged"));
            if (!QFile::rename(path, path + QStringLiteral(".damaged")))
                return {};
        }
    }
    const auto result = newest(stored, values);
    if (!newer && result != stored && !writeFile(path, profileText(result)))
        return {};
    return result;
}

} // namespace

ProfileValues newest(const ProfileValues &one, const ProfileValues &other) {
    auto result = one;
    for (auto it = other.cbegin(); it != other.cend(); ++it)
        if (const auto found = result.constFind(it.key()); found == result.cend() || found->changed < it->changed)
            result[it.key()] = *it;
    return result;
}

QByteArray profileText(const ProfileValues &values) {
    QJsonObject settings;
    for (auto it = values.cbegin(); it != values.cend(); ++it)
        settings[it.key()] = QJsonObject{{QStringLiteral("value"), it->value}, {QStringLiteral("changed"), it->changed}};
    return QJsonDocument(QJsonObject{{QStringLiteral("schema"), SCHEMA}, {QStringLiteral("settings"), settings}}).toJson();
}

std::optional<ProfileValues> readProfile(const QByteArray &text, bool &newer) {
    const auto json = QJsonDocument::fromJson(text).object();
    const int schema = json[QStringLiteral("schema")].toInt();
    newer = schema > SCHEMA;
    if (schema < 1 || !json[QStringLiteral("settings")].isObject())
        return {};
    ProfileValues values;
    const auto settings = json[QStringLiteral("settings")].toObject();
    for (auto it = settings.begin(); it != settings.end(); ++it)
        values[it.key()] = {it.value()[QStringLiteral("value")], it.value()[QStringLiteral("changed")].toInteger()};
    return values;
}

/** What a thread that reads and writes a folder shares with the store, which may be gone before the folder answers. */
struct ProfileStore::Job {
    std::mutex mutex;
    std::condition_variable done;
    ProfileStore *store;
    bool finished = false;
    std::optional<ProfileValues> result;
};

ProfileStore::ProfileStore(const QString &copies, Clock clock, QObject *parent)
    : QObject(parent), m_copies(copies), m_clock(std::move(clock)), m_values(readCopy({})) {
    m_patience.setSingleShot(true);
    m_patience.setInterval(PATIENCE);
    connect(&m_patience, &QTimer::timeout, this, [this] { setUnreachable(true); });
    m_retry.setSingleShot(true);
    m_retry.setInterval(RETRY);
    connect(&m_retry, &QTimer::timeout, this, &ProfileStore::synchronise);
}

ProfileStore::~ProfileStore() {
    const auto job = m_job;
    if (!job)
        return;
    std::unique_lock lock(job->mutex);
    if (!m_unreachable)
        job->done.wait_for(lock, std::chrono::milliseconds(PATIENCE), [&] { return job->finished; });
    job->store = nullptr;
    const bool reached = job->finished && job->result;
    lock.unlock();
    if (m_again && reached) // a change that came meanwhile: the folder answers, so this is quick
        synchroniseFile(m_folder, m_values);
}

void ProfileStore::setFolder(const QString &folder) {
    if (folder == m_folder)
        return;
    auto values = readCopy(folder);
    if (m_folder.isEmpty()) {
        // They go along, but anything that the folder has is newer. Others who use this computer do not get them.
        for (auto it = m_values.begin(); it != m_values.end(); ++it)
            it->changed = 0;
        values = newest(values, m_values);
        if (!m_copies.isEmpty())
            QFile::remove(copyOf({}));
    }
    m_folder = folder;
    if (m_job) {
        const std::lock_guard lock(m_job->mutex);
        m_job->store = nullptr; // whatever it finds out, it is about the other folder
    }
    m_job.reset();
    m_again = false;
    m_patience.stop();
    m_retry.stop();
    setUnreachable(false);
    take(values);
    writeCopy();
    synchronise();
}

QJsonValue ProfileStore::value(const QString &name, const QJsonValue &otherwise) const {
    const auto found = m_values.constFind(name);
    return found == m_values.cend() || found->value.type() != otherwise.type() ? otherwise : found->value;
}

void ProfileStore::set(const QString &name, const QJsonValue &value) {
    auto &entry = m_values[name];
    const bool different = entry.value != value;
    entry = {value, std::max(m_clock(), entry.changed + 1)}; // also when the clock of another computer was ahead
    writeCopy();
    synchronise();
    if (different)
        emit changed(name);
}

void ProfileStore::adopt(const QString &name, const QJsonValue &value) {
    if (m_values.contains(name))
        return;
    m_values[name] = {value, 0};
    writeCopy();
}

void ProfileStore::synchronise() {
    if (m_folder.isEmpty())
        return;
    m_again = m_job != nullptr;
    if (m_again)
        return;
    m_job = std::make_shared<Job>();
    m_job->store = this;
    // Not a QThread, which has to end before the app does: a drive that hangs would keep the app from closing.
    std::thread([job = m_job, folder = m_folder, values = m_values] {
        auto result = synchroniseFile(folder, values);
        const std::lock_guard lock(job->mutex);
        job->result = std::move(result);
        job->finished = true;
        job->done.notify_all();
        if (job->store)
            QMetaObject::invokeMethod(job->store, [job] {
                if (job->store) // which only its own thread changes
                    job->store->finish(job);
            }, Qt::QueuedConnection);
    }).detach();
    m_patience.start();
}

/** Uses what the folder has. */
void ProfileStore::finish(const std::shared_ptr<Job> &job) {
    if (job != m_job)
        return;
    m_job.reset();
    m_patience.stop();
    setUnreachable(!job->result);
    if (job->result) {
        const auto values = newest(*job->result, m_values); // something may have been set meanwhile
        if (values != m_values) {
            take(values);
            writeCopy();
        }
        if (m_again)
            synchronise();
    } else {
        m_retry.start();
    }
    m_again = m_again && m_job; // the next try takes everything
}

void ProfileStore::take(const ProfileValues &values) {
    const auto before = std::exchange(m_values, values);
    auto names = before.keys() + values.keys();
    names.removeDuplicates();
    for (const auto &name : std::as_const(names))
        if (before.value(name).value != values.value(name).value)
            emit changed(name);
}

void ProfileStore::setUnreachable(bool unreachable) {
    if (std::exchange(m_unreachable, unreachable) != unreachable)
        emit reachChanged();
}

/** The copy for a folder. Each has its own, so that members who share a computer do not get each other's settings. */
QString ProfileStore::copyOf(const QString &folder) const {
    const auto name = folder.isEmpty() ? QStringLiteral("own")
                                       : QString::fromLatin1(QCryptographicHash::hash(folder.toUtf8(), QCryptographicHash::Sha256)
                                                                 .toHex().left(16));
    return QDir(m_copies).filePath(QStringLiteral("profile-%1.json").arg(name));
}

ProfileValues ProfileStore::readCopy(const QString &folder) const {
    QFile file(copyOf(folder));
    bool newer = false;
    if (m_copies.isEmpty() || !file.open(QIODevice::ReadOnly))
        return {};
    return readProfile(file.readAll(), newer).value_or(ProfileValues());
}

void ProfileStore::writeCopy() const {
    if (!m_copies.isEmpty() && !(QDir().mkpath(m_copies) && writeFile(copyOf(m_folder), profileText(m_values))))
        qWarning() << "The settings can't be written to" << m_copies;
}
