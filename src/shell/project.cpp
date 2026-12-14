#include "project.h"

#include <QDebug>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

#include <utility>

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
    readEvents();
    readSaveState();
}

Project::~Project() { hc_destroy(m_context); }

bool Project::execute(const QByteArray &command) {
    return finish(hc_execute(m_context, command.constData(), nullptr));
}

bool Project::create(const QString &type, const hc_profiles *profiles, const QString &units) {
    return finish(hc_new_of_type(m_context, profiles, type.toUtf8().constData(),
                                 units.isEmpty() ? nullptr : units.toUtf8().constData()));
}

bool Project::open(const QString &path) { return finish(hc_open(m_context, path.toUtf8().constData())); }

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
                              project[QStringLiteral("path")].toString(), project[QStringLiteral("changes")].toInt(),
                              QDateTime::fromMSecsSinceEpoch(project[QStringLiteral("lastChange")].toInteger())};
    }
    return result;
}

std::optional<Project::Restored> Project::restore(const QString &id) {
    hc_restored restored;
    if (!finish(hc_restore(m_context, id.toUtf8().constData(), &restored)))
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

void Project::undo() { finish(hc_undo(m_context, nullptr)); }

void Project::redo() { finish(hc_redo(m_context, nullptr)); }

/** Looks at how a call ended, and passes on what it changed. */
bool Project::finish(int status) {
    if (status != HC_OK) {
        m_problem = QString::fromUtf8(hc_last_error());
        qWarning() << "The core refused:" << m_problem;
        readSaveState();
        return false;
    }
    readEvents();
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
    if (another)
        emit opened();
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
    m_path = QString::fromUtf8(state.path);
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
