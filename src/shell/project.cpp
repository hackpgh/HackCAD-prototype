#include "project.h"

#include "timeline.h"
#include "window_thread.h"

#include <QDebug>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
#include <QTimer>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace {

/** The clock of a project, for the core. */
std::int64_t milliseconds(void *clock) {
    return (*static_cast<std::function<QDateTime()> *>(clock))().toMSecsSinceEpoch();
}

/** A set of IDs in an order that is always the same. */
QStringList sorted(const QSet<QString> &ids) {
    QStringList list(ids.begin(), ids.end());
    list.sort();
    return list;
}

} // namespace

Project::Project(QObject *parent) : Project(Recovery{}, parent) {}

Project::Project(Recovery recovery, QObject *parent)
    : QObject(parent), m_context(hc_create()), m_clock(std::move(recovery.clock)) {
    if (!recovery.folder.isEmpty()) {
        if (hc_use_recovery(m_context, recovery.folder.toUtf8().constData(), m_clock ? &milliseconds : nullptr, &m_clock))
            qWarning() << "No recovery data is kept:" << hc_last_error();
        auto *timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, &Project::tick);
        timer->start(1000);
    }
    hc_on_rebuild(
        m_context,
        [](void *project) { // on the thread of the core, which must not wait for this one and touches nothing but the flag
            auto *self = static_cast<Project *>(project);
            if (!self->m_isWoken.exchange(true))
                QMetaObject::invokeMethod(self, &Project::poll, Qt::QueuedConnection);
        },
        this);
    readEvents();
    readOutline();
    readSaveState();
}

Project::~Project() { hc_destroy(m_context); } // which waits for the step that is being computed, if any

bool Project::execute(const QByteArray &command) {
    emit executing(command);
    const bool isDone = finishChange(hc_execute(m_context, command.constData(), nullptr));
    emit executed(command, isDone);
    return isDone;
}

bool Project::executeLater(const QByteArray &command) {
    emit executing(command);
    const auto status = hc_execute_later(m_context, command.constData(), nullptr);
    m_rebuildWaits = m_rebuildWaits || status == HC_OK; // first: those who hear of the change ask for it
    m_closed = m_closed && status != HC_OK;
    const bool isDone = finish(status);
    emit executed(command, isDone);
    return isDone;
}

void Project::requestRebuild() {
    if (!std::exchange(m_rebuildWaits, false))
        return;
    if (hc_request_rebuild(m_context) != HC_OK)
        qWarning() << "The core did not rebuild:" << hc_last_error();
    readEvents();
}

bool Project::create(const QString &type, const hc_profiles *profiles, const QString &units) {
    return create(Start{.type = type, .name = {}, .units = units, .toolSets = {}}, profiles);
}

bool Project::create(const Start &start, const hc_profiles *profiles, const QString &starter) {
    const auto type = start.type.toUtf8(), name = start.name.toUtf8(), units = start.units.toUtf8();
    QList<QByteArray> sets;
    for (const auto &set : start.toolSets)
        sets << set.toUtf8();
    std::vector<const char *> setIds;
    for (const auto &set : std::as_const(sets))
        setIds.push_back(set.constData());
    const hc_start wanted{type.constData(), units.isEmpty() ? nullptr : units.constData(), name.constData(), setIds.data(), setIds.size()};
    const auto starterId = starter.toUtf8();
    return finishOpening(hc_new_from_starter(m_context, profiles, &wanted, starter.isEmpty() ? nullptr : starterId.constData()));
}

bool Project::openSample(const QString &path, const QString &name) {
    return finishOpening(hc_new_from_sample(m_context, path.toUtf8().constData(), name.toUtf8().constData()));
}

std::optional<QByteArray> Project::sampleOffer() const {
    const char *offer = nullptr;
    if (hc_sample_offer(m_context, &offer) != HC_OK || !offer)
        return std::nullopt;
    return QByteArray(offer);
}

std::optional<QString> Project::publishSample(const QString &file, const QByteArray &publishing, QString *reason) {
    const std::unique_ptr<hc_context, decltype(&hc_destroy)> saved(hc_create(), &hc_destroy);
    const auto path = file.toUtf8();
    auto status = hc_open(saved.get(), path.constData());
    if (status == HC_NEWER_FILE) // the member agreed to that when the project was opened
        status = hc_open_newer(saved.get(), path.constData());
    const char *state = nullptr;
    if (status == HC_OK && hc_publish_sample(saved.get(), publishing.constData(), &state) == HC_OK && state)
        return QString::fromUtf8(state);
    if (reason)
        *reason = QString::fromUtf8(hc_last_error());
    return std::nullopt;
}

bool Project::open(const QString &path) {
    const auto status = hc_open(m_context, path.toUtf8().constData());
    const auto app = status == HC_NEWER_FILE ? QString::fromUtf8(hc_newer_app_version()) : QString();
    const bool opened = finishOpening(status);
    m_newerApp = app;
    return opened;
}

bool Project::openNewer(const QString &path) { return finishOpening(hc_open_newer(m_context, path.toUtf8().constData())); }

void Project::close() {
    const bool before = std::exchange(m_closed, true);
    m_rebuildWaits = false;
    if (!finish(hc_new(m_context)))
        m_closed = before;
}

bool Project::save(const QString &path) {
    auto state = m_saveState;
    state.saving = true;
    setSaveState(state);
    return finish(hc_save(m_context, path.toUtf8().constData()));
}

QList<Project::Recoverable> Project::recoverable() {
    const char *text = nullptr;
    if (hc_list_recoverable(m_context, &text) != HC_OK) {
        qWarning() << "The core refused:" << hc_last_error();
        return {};
    }
    QList<Recoverable> result;
    for (const auto &value : QJsonDocument::fromJson(text).array()) {
        const auto project = value.toObject();
        result << Recoverable{project[QStringLiteral("id")].toString(), project[QStringLiteral("name")].toString(),
                              QDir::fromNativeSeparators(project[QStringLiteral("path")].toString()), project[QStringLiteral("changes")].toInt(),
                              QDateTime::fromMSecsSinceEpoch(project[QStringLiteral("lastChange")].toInteger())};
    }
    return result;
}

std::optional<Project::Restored> Project::restore(const QString &id) {
    hc_restored restored;
    if (!finishOpening(hc_restore(m_context, id.toUtf8().constData(), &restored)))
        return std::nullopt;
    return Restored{int(restored.left_out), QDateTime::fromMSecsSinceEpoch(restored.last_change)};
}

bool Project::discard(const QString &id) { return finish(hc_discard_recovery(m_context, id.toUtf8().constData())); }

Project::Length Project::show(double length) const {
    hc_length shown;
    if (hc_show_length(m_context, length, &shown) != HC_OK) {
        qWarning() << "The core can't show a length:" << hc_last_error();
        return {};
    }
    return {QString::fromUtf8(shown.text), QString::fromUtf8(shown.other), shown.rounded != 0};
}

std::optional<double> Project::readLength(const QString &text) {
    double length = 0;
    if (hc_read_length(m_context, text.toUtf8().constData(), &length) == HC_OK)
        return length;
    m_problem = QString::fromUtf8(hc_last_error());
    return std::nullopt;
}

Project::Mesh Project::mesh(const QString &body) {
    // Fine enough for a screen: 0.05 mm off a round face at most, and facets that meet at 12 degrees.
    const hc_mesh *mesh = nullptr;
    if (const auto status = hc_fetch_mesh(m_context, body.toUtf8().constData(), 0.05, 12, &mesh); status != HC_OK) {
        if (status != HC_NOT_FOUND) // which is how the core says that a feature makes no body
            qWarning() << "No shape for" << body << "-" << hc_last_error();
        return nullptr;
    }
    return Mesh(mesh);
}

Project::Mesh Project::shapeMesh(const QByteArray &shape) {
    const hc_mesh *mesh = nullptr;
    return hc_fetch_shape_mesh(shape.constData(), 0.05, 12, &mesh) == HC_OK ? Mesh(mesh) : nullptr;
}

void Project::tick() {
    hc_tick(m_context);
    readSaveState();
}

void Project::undo() {
    if (finishChange(hc_undo(m_context, nullptr)))
        emit undone();
}

void Project::redo() {
    if (finishChange(hc_redo(m_context, nullptr)))
        emit redone();
}

bool Project::isReadOnly() const {
    const QFileInfo file(m_path);
    return !m_path.isEmpty() && file.exists() && !file.isWritable();
}

std::optional<hc_face> Project::measureFace(const QString &body, std::uint32_t face) const {
    hc_face measured;
    if (hc_measure_face(m_context, body.toUtf8().constData(), face, &measured) != HC_OK)
        return std::nullopt;
    return measured;
}

std::optional<double> Project::measureEdge(const QString &body, std::uint32_t edge) const {
    double length = 0;
    if (hc_measure_edge(m_context, body.toUtf8().constData(), edge, &length) != HC_OK)
        return std::nullopt;
    return length;
}

QString Project::showArea(double area) const {
    const char *text = nullptr;
    if (hc_show_area(m_context, area, &text) != HC_OK) {
        qWarning() << "The core can't show an area:" << hc_last_error();
        return {};
    }
    return QString::fromUtf8(text);
}

std::optional<QByteArray> Project::query(const QString &view, const QByteArray &arguments, QString *reason) const {
    const char *text = nullptr;
    if (hc_query(m_context, view.toUtf8().constData(), arguments.constData(), &text) != HC_OK) {
        if (reason)
            *reason = QString::fromUtf8(hc_last_error());
        return std::nullopt;
    }
    return QByteArray(text);
}

std::shared_ptr<const QList<HistoryPart>> Project::history() const {
    if (!m_history) {
        ++m_historyReads;
        const auto view = query(QStringLiteral("history"));
        if (!view)
            return std::make_shared<const QList<HistoryPart>>(); // not kept: asked again the next time
        m_history = std::make_shared<const QList<HistoryPart>>(readHistory(*view));
    }
    return m_history;
}

std::shared_ptr<hc_apart> Project::queryApart(const QString &view, const QByteArray &arguments, QString *reason) const {
    Q_ASSERT(onWindowThread());
    hc_apart *apart = nullptr;
    if (hc_query_apart(m_context, view.toUtf8().constData(), arguments.constData(), &apart) != HC_OK) {
        if (reason)
            *reason = QString::fromUtf8(hc_last_error());
        return nullptr;
    }
    return {apart, &hc_free_apart};
}

namespace {

/** What hc_take_export() or hc_take_cutting() took, freed with its own function; null and the reason when the core refused. */
template <typename Taken>
std::shared_ptr<Taken> takeWith(hc_status (*take)(hc_context *, const char *, Taken **), void (*release)(Taken *), hc_context *context,
                                const QByteArray &request, QString *reason) {
    Taken *taken = nullptr;
    if (take(context, request.constData(), &taken) != HC_OK) {
        if (reason)
            *reason = QString::fromUtf8(hc_last_error());
        return nullptr;
    }
    return {taken, release};
}

} // namespace

std::shared_ptr<hc_export> Project::takeExport(const QByteArray &request, QString *reason) const {
    Q_ASSERT(onWindowThread());
    return takeWith(&hc_take_export, &hc_free_export, m_context, request, reason);
}

std::shared_ptr<hc_cutting> Project::takeCutting(const QByteArray &request, QString *reason) const {
    Q_ASSERT(onWindowThread());
    return takeWith(&hc_take_cutting, &hc_free_cutting, m_context, request, reason);
}

std::shared_ptr<hc_process_export> Project::takeProcessExport(const QByteArray &request, QString *reason) const {
    Q_ASSERT(onWindowThread());
    return takeWith(&hc_take_process_export, &hc_free_process_export, m_context, request, reason);
}

std::shared_ptr<hc_simulation> Project::takeSimulation(const QByteArray &request, QString *reason) const {
    Q_ASSERT(onWindowThread());
    return takeWith(&hc_take_simulation, &hc_free_simulation, m_context, request, reason);
}

std::shared_ptr<hc_post> Project::takePost(const QByteArray &request, const hc_simulation *simulation, QString *reason) const {
    Q_ASSERT(onWindowThread());
    hc_post *taken = nullptr;
    if (hc_take_post(m_context, request.constData(), simulation, &taken) != HC_OK) {
        if (reason)
            *reason = QString::fromUtf8(hc_last_error());
        return nullptr;
    }
    return {taken, &hc_free_post};
}

bool Project::exportCircuit(const QString &path, QString *reason) const {
    Q_ASSERT(onWindowThread());
    if (hc_export_circuit(m_context, path.toUtf8().constData()) == HC_OK)
        return true;
    if (reason)
        *reason = QString::fromUtf8(hc_last_error());
    return false;
}


std::optional<QByteArray> Project::readApart(hc_apart &apart, const std::atomic<bool> &stop) {
    const char *text = nullptr;
    const auto asked = [](void *flag) { return static_cast<const std::atomic<bool> *>(flag)->load() ? 1 : 0; };
    if (hc_read_apart(&apart, asked, const_cast<std::atomic<bool> *>(&stop), &text) != HC_OK) // the core only reads the flag
        return std::nullopt;
    return QByteArray(text);
}

/** The type that the project has, and the one it is shown as. */
std::pair<QString, QString> Project::typeIn(const hc_profiles *profiles) const {
    hc_project project;
    if (hc_get_project(m_context, profiles, &project) != HC_OK) {
        qWarning() << "The core gave no type:" << hc_last_error();
        return {};
    }
    return {QString::fromUtf8(project.type), QString::fromUtf8(project.used_type)};
}

/** finish() for what puts another project in the place of this one. */
bool Project::finishOpening(int status) {
    m_rebuildWaits = m_rebuildWaits && status != HC_OK;
    const bool before = m_closed;
    m_closed = before && status != HC_OK; // those who hear of the project ask for this
    return finish(status);
}

/** finish() for what changes the project. The shapes follow when they are ready. */
bool Project::finishChange(int status) {
    m_rebuildWaits = m_rebuildWaits && status != HC_OK; // every change but executeLater() rebuilds what waited
    m_closed = m_closed && status != HC_OK;
    return finish(status);
}

/** Takes what the thread of the core has ready. */
void Project::poll() {
    m_isWoken = false; // first, so that what comes from now on wakes this again
    readEvents();
}

bool Project::waitForRebuild(int milliseconds) {
    m_rebuildWaits = false; // hc_wait_rebuild() asks for it first
    const bool isReady = hc_wait_rebuild(m_context, milliseconds) == HC_OK;
    readEvents();
    return isReady;
}

/** Looks at how a call ended, and passes on what it changed. */
bool Project::finish(int status) {
    if (status != HC_OK) {
        m_problem = QString::fromUtf8(hc_last_error());
        qWarning() << "The core refused:" << m_problem;
        readSaveState();
        return false;
    }
    readEvents();
    readOutline(); // saving may have changed the name
    readSaveState();
    return true;
}

/** Passes on what the core did since the last time. */
void Project::readEvents() {
    Q_ASSERT(onWindowThread()); // Project alone writes the copies of the model, and only there
    const char *text = nullptr;
    if (hc_poll_events(m_context, &text) != HC_OK) {
        qWarning() << "The core gave no events:" << hc_last_error();
        return;
    }
    QJsonArray document, rebuild;
    std::optional<quint64> preview;
    for (const auto &event : QJsonDocument::fromJson(text).array())
        if (const auto type = event[QStringLiteral("type")]; type == QLatin1String("preview_ready"))
            preview = quint64(event[QStringLiteral("number")].toInteger());
        else
            (type == QLatin1String("document_changed") ? document : rebuild).append(event);
    if (!document.isEmpty())
        readDocument(document);
    if (!rebuild.isEmpty())
        readRebuild(rebuild);
    if (preview) // only the newest one can be taken
        emit previewReady(*preview);
}

quint64 Project::requestPreview(const QByteArray &command) {
    std::uint64_t number = 0;
    if (hc_request_preview(m_context, command.constData(), &number) != HC_OK) {
        m_problem = QString::fromUtf8(hc_last_error());
        return 0;
    }
    return number;
}

std::optional<Project::Preview> Project::takePreview() {
    const char *result = nullptr;
    const hc_mesh *mesh = nullptr;
    if (hc_take_preview(m_context, &result, &mesh) != HC_OK)
        return std::nullopt;
    return Preview{.result = QJsonDocument::fromJson(result).object(), .mesh = Mesh(mesh)};
}

void Project::cancelPreview() { hc_cancel_preview(m_context); }

/** Passes on which features are different. Every event says what can be undone after it, so there the last one counts. */
void Project::readDocument(const QJsonArray &events) {
    Q_ASSERT(onWindowThread());
    m_history.reset(); // before any signal of this change: who hears one reads the history anew
    const auto before = m_features;
    QSet<QString> different;
    bool another = false;
    QStringList notices;
    for (const auto &value : events) {
        const auto event = value.toObject();
        for (const auto &text : event[QStringLiteral("notices")].toArray())
            notices << text.toString();
        m_isOpening = event[QStringLiteral("cause")].toString() == QLatin1String("opened");
        if (m_isOpening) {
            different += m_features; // another document, which may use the same IDs
            m_features.clear();
            another = true;
        }
        for (const auto *list : {"added", "changed", "removed"}) {
            for (const auto &entry : event[QLatin1StringView(list)].toArray()) {
                const auto entity = entry.toObject();
                if (entity[QStringLiteral("kind")].toString() != QLatin1String("feature"))
                    continue;
                const auto id = entity[QStringLiteral("id")].toString();
                different.insert(id);
                if (QLatin1StringView(list) == QLatin1String("removed"))
                    m_features.remove(id);
                else
                    m_features.insert(id);
            }
        }
    }
    readOutline();
    if (another) {
        const auto gone = std::exchange(m_bodies, {});
        const bool moved = std::exchange(m_rebuild, {}) != Rebuild{};
        emit opened();
        if (!gone.isEmpty())
            emit bodiesChanged({}, sorted(gone));
        if (moved)
            emit rebuildMoved();
    }
    if (!different.isEmpty())
        emit featuresChanged(sorted(different & m_features), sorted((different & before) - m_features));

    const auto last = events.last().toObject();
    const auto step = [&](const QString &member) -> std::optional<Step> {
        if (!last.contains(member))
            return std::nullopt;
        const auto value = last[member].toObject();
        return Step{value[QStringLiteral("command")].toString(), value[QStringLiteral("name")].toString()};
    };
    m_undo = step(QStringLiteral("undo"));
    m_redo = step(QStringLiteral("redo"));
    readUnits();
    emit changed();
    if (!notices.isEmpty())
        emit noticed(notices);
}

/** Passes on how far the rebuild is, and which bodies it made. */
void Project::readRebuild(const QJsonArray &events) {
    Q_ASSERT(onWindowThread());
    QElapsedTimer shown;
    shown.start();
    auto rebuild = m_rebuild;
    QSet<QString> different, gone;
    std::optional<qint64> took;
    for (const auto &value : events) {
        const auto event = value.toObject();
        const auto type = event[QStringLiteral("type")].toString();
        if (type == QLatin1String("rebuild_started")) {
            rebuild = {.isRunning = true, .done = 0, .steps = event[QStringLiteral("steps")].toInt()};
        } else if (type == QLatin1String("rebuild_step")) {
            ++rebuild.done;
        } else if (type == QLatin1String("rebuild_cancelled")) {
            rebuild = {};
        } else if (type == QLatin1String("rebuild_ended")) {
            rebuild = {};
            for (const auto &body : event[QStringLiteral("changed")].toArray()) {
                different.insert(body.toString());
                gone.remove(body.toString());
            }
            for (const auto &body : event[QStringLiteral("removed")].toArray()) {
                gone.insert(body.toString());
                different.remove(body.toString());
            }
            took = event[QStringLiteral("milliseconds")].toInteger();
        }
    }
    m_bodies += different;
    m_bodies -= gone;
    const bool moved = std::exchange(m_rebuild, rebuild) != rebuild, isNews = !m_isOpening;
    if (took)
        emit bodiesChanged(sorted(different), sorted(gone)); // also when none is: every rebuild tells how the steps stand
    if (moved)
        emit rebuildMoved();
    if (took && isNews)
        emit rebuilt(*took + shown.elapsed()); // the viewport has fetched the meshes by now
}

/** Asks the core for the name, the tool sets and the parts. */
void Project::readOutline() {
    Q_ASSERT(onWindowThread());
    const char *text = nullptr;
    if (hc_get_outline(m_context, &text) != HC_OK) {
        qWarning() << "The core gave no outline:" << hc_last_error();
        return;
    }
    const auto outline = QJsonDocument::fromJson(text).object();
    m_toolSets = outline[QStringLiteral("toolSets")].toVariant().toStringList();
    m_parts.clear();
    for (const auto &value : outline[QStringLiteral("parts")].toArray()) {
        const auto part = value.toObject();
        Part read{part[QStringLiteral("id")].toString(), part[QStringLiteral("name")].toString(), {}};
        for (const auto &entry : part[QStringLiteral("features")].toArray()) {
            const auto feature = entry.toObject();
            read.features << Feature{feature[QStringLiteral("id")].toString(), feature[QStringLiteral("type")].toString(),
                                     feature[QStringLiteral("name")].toString()};
        }
        m_parts << read;
    }
    if (const auto name = outline[QStringLiteral("name")].toString(); name != m_name) {
        m_name = name;
        emit nameChanged();
    }
}

/** Asks the core for the units. */
void Project::readUnits() {
    Q_ASSERT(onWindowThread());
    hc_project project;
    if (hc_get_project(m_context, nullptr, &project) != HC_OK) {
        qWarning() << "The core gave no units:" << hc_last_error();
        return;
    }
    const Units units{QString::fromUtf8(project.units), QString::fromUtf8(project.precision)};
    if (units == m_units)
        return;
    m_units = units;
    emit unitsChanged();
}

/** Asks the core whether the project is saved. */
void Project::readSaveState() {
    Q_ASSERT(onWindowThread());
    hc_save_state state;
    if (hc_get_save_state(m_context, &state) != HC_OK) {
        qWarning() << "The core gave no save state:" << hc_last_error();
        return;
    }
    if (const auto path = QDir::fromNativeSeparators(QString::fromUtf8(state.path)); path != m_path) {
        m_path = path;
        emit nameChanged();
    }
    setSaveState({state.unsaved != 0, false, state.copy_time ? QDateTime::fromMSecsSinceEpoch(state.copy_time) : QDateTime(),
                  QString::fromUtf8(state.problem)});
}

/** Tells the windows when something is different. */
void Project::setSaveState(const SaveState &state) {
    if (state == m_saveState)
        return;
    m_saveState = state;
    emit saveStateChanged();
}
