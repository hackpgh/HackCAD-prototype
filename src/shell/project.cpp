#include "project.h"

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

#include <utility>
#include <vector>

namespace {

/** The clock of a project, for the core. */
std::int64_t milliseconds(void *clock) {
    return (*static_cast<std::function<QDateTime()> *>(clock))().toMSecsSinceEpoch();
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
    m_time.start();
    readEvents();
    readOutline();
    readSaveState();
}

Project::~Project() { hc_destroy(m_context); }

bool Project::execute(const QByteArray &command) {
    const auto started = m_time.elapsed();
    return finishChange(hc_execute(m_context, command.constData(), nullptr), started);
}

bool Project::create(const QString &type, const hc_profiles *profiles, const QString &units) {
    return create(Start{.type = type, .name = {}, .units = units, .toolSets = {}}, profiles);
}

bool Project::create(const Start &start, const hc_profiles *profiles) {
    const auto type = start.type.toUtf8(), name = start.name.toUtf8(), units = start.units.toUtf8();
    QList<QByteArray> sets;
    for (const auto &set : start.toolSets)
        sets << set.toUtf8();
    std::vector<const char *> setIds;
    for (const auto &set : std::as_const(sets))
        setIds.push_back(set.constData());
    const hc_start wanted{type.constData(), units.isEmpty() ? nullptr : units.constData(), name.constData(), setIds.data(), setIds.size()};
    return finishOpening(hc_new_project(m_context, profiles, &wanted));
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

void Project::tick() {
    hc_tick(m_context);
    readSaveState();
}

void Project::undo() {
    const auto started = m_time.elapsed();
    finishChange(hc_undo(m_context, nullptr), started);
}

void Project::redo() {
    const auto started = m_time.elapsed();
    finishChange(hc_redo(m_context, nullptr), started);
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
    const bool before = m_closed;
    m_closed = before && status != HC_OK; // those who hear of the project ask for this
    return finish(status);
}

/** finish() for what changes the project, with how long the shapes took. */
bool Project::finishChange(int status, qint64 started) {
    m_closed = m_closed && status != HC_OK;
    m_shapes = false;
    if (!finish(status))
        return false;
    if (m_shapes)
        emit rebuilt(m_time.elapsed() - started); // the viewport has fetched the meshes by now
    return true;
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

/** Passes on which features are different. Every event says what can be undone after it, so there the last one counts. */
void Project::readEvents() {
    const char *text = nullptr;
    if (hc_poll_events(m_context, &text) != HC_OK) {
        qWarning() << "The core gave no events:" << hc_last_error();
        return;
    }
    const auto events = QJsonDocument::fromJson(text).array();
    if (events.isEmpty())
        return;
    const auto before = m_features;
    QSet<QString> different;
    bool another = false;
    for (const auto &value : events) {
        const auto event = value.toObject();
        if (event[QStringLiteral("cause")].toString() == QLatin1String("opened")) {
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
    const auto sorted = [](const QSet<QString> &ids) {
        QStringList list(ids.begin(), ids.end());
        list.sort();
        return list;
    };
    readOutline();
    if (another)
        emit opened();
    m_shapes = !different.isEmpty();
    if (m_shapes)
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
}

/** Asks the core for the name, the tool sets and the parts. */
void Project::readOutline() {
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
