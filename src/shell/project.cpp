#include "project.h"

#include "hackcad/hc_api.h"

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

/** Every event says what can be undone after it, so the last one counts. */
void Project::readEvents() {
    const char *text = nullptr;
    if (hc_poll_events(m_context, &text) != HC_OK) {
        qWarning() << "The core gave no events:" << hc_last_error();
        return;
    }
    const auto events = QJsonDocument::fromJson(text).array();
    if (events.isEmpty())
        return;
    const auto last = events.last().toObject();
    const auto step = [&](const QString &member) -> std::optional<Step> {
        if (!last.contains(member))
            return std::nullopt;
        const auto value = last[member].toObject();
        return Step{value[QStringLiteral("command")].toString(), value[QStringLiteral("name")].toString()};
    };
    m_undo = step(QStringLiteral("undo"));
    m_redo = step(QStringLiteral("redo"));
    emit changed();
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
